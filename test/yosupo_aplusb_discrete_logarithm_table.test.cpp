#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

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

    auto pow_mod = [](ll a, ll e, ll m) {
        ll r = 1 % m;
        a = (a % m + m) % m;
        while (e > 0) {
            if (e & 1) r = (ll)((__uint128_t)r * a % m);
            a = (ll)((__uint128_t)a * a % m);
            e >>= 1;
        }
        return r;
    };

    {
        const ll m = 5005;
        ll x_ord2 = 0;
        for (ll v = 2; v < m - 1; ++v) {
            if (gcd(v, m) == 1 && v * v % m == 1) {
                x_ord2 = v;
                break;
            }
        }
        assert(x_ord2 != 0);
        for (ll w : {0LL, 1LL, 2LL, 10LL}) {
            const DiscreteLogarithmTable tab(x_ord2, m, w);
            assert(tab.log(1) == 0);
            assert(tab.log(x_ord2) == 1);
            assert(tab.log(m - 1) == -1);
            assert(tab.log(2) == -1);
        }
    }

    {
        const ll p1 = 10007, p2 = 10009, m = p1 * p2;
        ll base = 2;
        while (gcd(base, m) != 1) ++base;
        for (ll w : {0LL, 64LL, 5000LL}) {
            const DiscreteLogarithmTable tab(base, m, w);
            for (ll e : {0LL, 1LL, 2LL, 63LL, 64LL, 65LL, 5000LL, 123456LL}) {
                ll y = pow_mod(base, e, m);
                assert(tab.log(y) == discrete_logarithm(base, y, m));
            }
            ll non_member = 0;
            for (ll v = 2; v < m; ++v) {
                if (v % p1 == p1 - 1 && v % p2 == 1) {
                    non_member = v;
                    break;
                }
            }
            assert(non_member != 0 && pow_mod(non_member, 2, m) == 1);
            assert(tab.log(non_member) == -1);
            assert(discrete_logarithm(base, non_member, m) == -1);
        }
    }

    {
        const ll p = 1000000007;
        for (ll w : {10000LL, 40000LL}) {
            const DiscreteLogarithmTable prim(5, p, w);
            for (ll e : {0LL, 1LL, 9999LL, 10000LL, 10001LL, 40000LL, 500000002LL, 500000003LL, 500000004LL, 1000000005LL}) {
                assert(prim.log(pow_mod(5, e, p)) == e);
            }
            assert(prim.log(0) == -1);
        }
        const DiscreteLogarithmTable qr(25, p, 40000);
        for (ll e : {0LL, 1LL, 12345LL, 40000LL, 500000002LL}) {
            assert(qr.log(pow_mod(25, e, p)) == e);
        }
        assert(qr.log(5) == -1);
        assert(qr.log(p - 1) == -1);
    }

    for (ll p : {(1LL << 31) - 1, (1LL << 31) + 11, (1LL << 32) - 5, (1LL << 32) + 15, 2LL * 1000000000039LL}) {
        ll base = 3;
        while (gcd(base, p) != 1) ++base;
        for (ll w : {0LL, 10000LL}) {
            const DiscreteLogarithmTable tab(base, p, w);
            for (ll e : {0LL, 1LL, 2LL, 37LL, 10000LL, 10001LL, 1234567LL}) {
                ll y = pow_mod(base, e, p);
                assert(tab.log(y) == discrete_logarithm(base, y, p));
            }
            assert(tab.log(0) == -1);
        }
    }

    {
        const ll m = 12LL * 10007;
        const ll base = 30;
        const DiscreteLogarithmTable tab(base, m, 64);
        for (ll e : {0LL, 1LL, 2LL, 3LL, 4LL, 63LL, 64LL, 65LL, 5000LL, 10007LL}) {
            ll y = pow_mod(base, e, m);
            assert(tab.log(y) == discrete_logarithm(base, y, m));
        }
        assert(tab.log(0) == -1);
        assert(tab.log(6) == -1);
        assert(tab.log(12) == discrete_logarithm(base, 12, m));
    }

    {
        const ll m = 2LL * 243 * 125 * 49;
        const DiscreteLogarithmTable tab(7, m, 200);
        for (ll e : {0LL, 1LL, 199LL, 200LL, 201LL, 10000LL}) {
            ll y = pow_mod(7, e, m);
            assert(tab.log(y) == discrete_logarithm(7, y, m));
        }
        assert(tab.log(2) == -1);
    }
}
