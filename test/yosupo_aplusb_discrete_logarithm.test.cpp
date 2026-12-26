#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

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
    for (int mod = 1; mod <= 90; ++mod) {
        for (int x = 0; x < mod; ++x) {
            const auto first = first_exponents(x, mod);
            for (int y = 0; y < mod; ++y) {
                assert(discrete_logarithm(x, y, mod) == first[y]);
                assert(discrete_logarithm(x - mod, y - mod, mod) == first[y]);
            }
        }
    }
    for (ll x : {LLONG_MIN, LLONG_MAX}) {
        for (int mod : {1, 2, 17, 64, 81, 1000}) {
            const auto first = first_exponents(x, mod);
            for (ll y : {LLONG_MIN, LLONG_MAX, 0LL, 1LL}) {
                ll normalized = (y % mod + mod) % mod;
                assert(discrete_logarithm(x, y, mod) == first[normalized]);
            }
        }
    }
    assert(discrete_logarithm(0, 0, 1000000007) == 1);
    assert(discrete_logarithm(0, 1, 1000000007) == 0);
    assert(discrete_logarithm(2, 0, 1LL << 60) == 60);
    assert(discrete_logarithm(2, 1LL << 40, 1LL << 60) == 40);
    assert(discrete_logarithm(2, 3LL << 40, 1LL << 60) == -1);
    for (ll mod : {998244353LL, 1000000000039LL}) {
        assert(discrete_logarithm(1, 2, mod) == -1);
        assert(discrete_logarithm(mod - 1, 2, mod) == -1);
        assert(discrete_logarithm(mod - 1, mod - 1, mod) == 1);
    }
    assert(discrete_logarithm(-7, 3067833782LL, 4294967295LL) == 65535);
    assert(discrete_logarithm(-3, 1431655765LL, 4294967296LL) == 1073741823);
    assert(discrete_logarithm(-3, 2863311531LL, 4294967297LL) == 11167359);
    assert(discrete_logarithm(-3, 2863311527LL, 4294967291LL) == 4294967289LL);
    assert(discrete_logarithm(2, 500000000020LL, 1000000000039LL) == 500000000018LL);
    assert(discrete_logarithm((1LL << 52) + 12, 19695914713088LL, (1LL << 25) * 1000003) == 12345);
    assert(discrete_logarithm(-1, 2, LLONG_MAX) == -1);
    assert(discrete_logarithm(-2, -8, LLONG_MAX) == 3);
    assert(discrete_logarithm(740267924, 2, 995812693) == -1);
    assert(discrete_logarithm(740267924, 121854227, 995812693) == 31556);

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

    for (ll p : {1000000007LL, (1LL << 31) - 1, (1LL << 31) + 11, (1LL << 32) - 5, (1LL << 32) + 15}) {
        ll g = 5;
        for (ll e : {0LL, 1LL, 31LL, 32LL, 33LL, 100000LL, 500000003LL}) {
            ll y = pow_mod(g, e, p);
            ll got = discrete_logarithm(g, y, p);
            assert(got >= 0 && got <= e && pow_mod(g, got, p) == y);
        }
    }
    {
        const ll p = 1000000007LL;
        assert(discrete_logarithm(25, 5, p) == -1);
        assert(discrete_logarithm(25, p - 1, p) == -1);
        assert(discrete_logarithm(25, pow_mod(25, 500000002LL, p), p) == 500000002LL);
    }
    {
        const ll p1 = 10007, p2 = 10009, m = p1 * p2;
        ll non_member = 0;
        for (ll v = 2; v < m; ++v) {
            if (v % p1 == p1 - 1 && v % p2 == 1) {
                non_member = v;
                break;
            }
        }
        assert(non_member != 0 && pow_mod(non_member, 2, m) == 1);
        assert(discrete_logarithm(2, non_member, m) == -1);
        assert(discrete_logarithm(4, non_member, m) == -1);
    }
    {
        const ll m = 2LL * 1000000000039LL;
        ll y = pow_mod(5, 123456789LL, m);
        assert(discrete_logarithm(5, y, m) == 123456789LL);
        assert(discrete_logarithm(5, 2, m) == -1);
    }
}
