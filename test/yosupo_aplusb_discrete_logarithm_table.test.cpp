#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../math/modular_equation/discrete_logarithm_table.cpp"
#include "../math/modular_equation/discrete_logarithm.cpp"

vector<ll> first_exponents(ll x, int mod) {
    vector<ll> first(mod, -1);
    x %= mod;
    if (x < 0) x += mod;
    ll value = 1 % mod;
    for (ll e = 0; first[value] < 0; ++e) {
        first[value] = e;
        value = value * x % mod;
    }
    return first;
}

int main() {
    for (int mod = 1; mod <= 120; ++mod) {
        for (int x = 0; x < mod; ++x) {
            const auto first = first_exponents(x, mod);
            const DiscreteLogarithmTable table(x, mod), negative(x - mod, mod);
            for (int y = mod - 1; y >= 0; --y) {
                for (ll value : {ll(y), ll(y - mod), ll(y + 3 * mod)}) {
                    assert(table.log(value) == first[y]);
                    assert(negative.log(value) == first[y]);
                }
            }
            for (ll y : {LLONG_MIN, LLONG_MAX}) {
                ll normalized = (y % mod + mod) % mod;
                assert(table.log(y) == first[normalized]);
            }
            const auto copy = table;
            assert(copy.log(1) == 0);
            vector<ll> widths = {1, 2, 7, mod / 2 + 1, mod, LLONG_MAX};
            if (mod <= 30) {
                for (int width = 1; width <= mod; ++width) widths.push_back(width);
            }
            for (ll width : widths) {
                const DiscreteLogarithmTable tuned(x - mod, mod, width);
                for (int y = 0; y < mod; ++y) assert(tuned.log(y - mod) == first[y]);
            }
        }
    }
    for (ll x : {LLONG_MIN, LLONG_MAX}) {
        for (int mod : {1, 2, 17, 64, 81, 1000}) {
            const auto first = first_exponents(x, mod);
            const DiscreteLogarithmTable table(x, mod);
            for (int y = 0; y < mod; ++y) assert(table.log(y) == first[y]);
        }
    }
    mt19937_64 rng(363);
    for (ll mod : {1000000007LL, 1000000000LL}) {
        const DiscreteLogarithmTable table(3, mod);
        for (int i = 0; i < 20; ++i) {
            ll y = rng() % mod;
            assert(table.log(y) == discrete_logarithm(3, y, mod));
        }
    }
    for (ll mod : {998244353LL, 1000000000039LL}) {
        const DiscreteLogarithmTable one(1, mod), minus_one(mod - 1, mod);
        assert(one.log(1) == 0);
        assert(one.log(2) == -1);
        assert(minus_one.log(-1) == 1);
        assert(minus_one.log(2) == -1);
        assert(minus_one.log(1) == 0);
    }
    const ll boundary = 1LL << 32;
    for (ll mod : {boundary - 1, boundary, boundary + 1}) {
        const DiscreteLogarithmTable table(2, mod, 7);
        const auto copy = table;
        assert(copy.log(1LL << 31) == 31);
        assert(copy.log(boundary) == (mod == boundary - 1 ? 0 : 32));
        assert(copy.log(3) == -1);
    }
    const ll prime = 998244353, mod = 2 * prime, base = prime + 3;
    const DiscreteLogarithmTable normal(base, mod), tuned(base, mod, 1 << 17);
    for (ll e : {0LL, 1LL, 1LL << 17, (1LL << 17) + 1, prime - 2, prime - 1}) {
        ll y = 1, factor = base;
        for (ll n = e; n; n >>= 1) {
            if (n & 1) y = y * factor % mod;
            factor = factor * factor % mod;
        }
        assert(normal.log(y) == e);
        assert(tuned.log(y) == e);
    }
    assert(normal.log(0) == -1 && tuned.log(3) == -1);
    for (ll width : {0LL, 1LL, LLONG_MAX}) {
        const DiscreteLogarithmTable many_factors(2, 3 * (1LL << 61), width);
        assert(many_factors.log(1LL << 60) == 60);
        assert(many_factors.log(1LL << 61) == 61);
        assert(many_factors.log(1LL << 62) == 62);
        assert(many_factors.log(3) == -1);
        const DiscreteLogarithmTable short_cycle(-1, LLONG_MAX, width);
        assert(short_cycle.log(-1) == 1 && short_cycle.log(2) == -1);
    }
    for (ll width : {1, 7, 32, 128}) {
        const DiscreteLogarithmTable wide(-2, 2 * ((1LL << 61) - 1), width);
        assert(wide.log(2) == 62);
        assert(wide.log(1LL << 61) == 122);
        assert(wide.log(6) == -1);
    }
}
