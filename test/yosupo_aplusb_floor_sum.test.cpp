#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;
#include "../math/integer/floor_sum.cpp"
#include "../math/modular/modint.cpp"
#include "../math/modular/modint_arbitrary.cpp"

inline __int128 brute(ll n, ll m, ll a, ll b) {
    __int128 ans = 0;
    for (ll i = 0; i < n; ++i) {
        __int128 x = (__int128)a * i + b;
        ans += x / m - (x % m < 0);
    }
    return ans;
}

inline void check(ll n, ll m, ll a, ll b) {
    __int128 expected = brute(n, m, a, b);
    if (expected >= LLONG_MIN && expected <= LLONG_MAX) {
        assert(floor_sum(n, m, a, b) == expected);
    }
    assert(floor_sum<__int128>(n, m, a, b) == expected);
    assert(floor_sum<mint>(n, m, a, b) == mint(expected));
    assert(floor_sum<dynamic_mint>(n, m, a, b) == dynamic_mint(expected));
}

inline void self_check() {
    static_assert(is_same_v<decltype(floor_sum(0, 1, 0, 0)), ll>);
    static_assert(is_same_v<decltype(floor_sum<mint>(0, 1, 0, 0)), mint>);
    dynamic_mint::set_mod(1000);
    assert(floor_sum<mint>(4000000000LL, 1, 2, 0).val == 469423897);
    assert(floor_sum<mint>(LLONG_MAX, 1, LLONG_MIN, LLONG_MAX).val == 644042950);
    assert(floor_sum<dynamic_mint>(LLONG_MAX, 1, LLONG_MIN, LLONG_MAX).val == 681);
    assert(floor_sum<mint>(LLONG_MAX, LLONG_MAX, -1, 0) == mint(1 - LLONG_MAX));
    assert(floor_sum(LLONG_MAX, LLONG_MAX, -1, 0) == 1 - LLONG_MAX);
    assert(floor_sum(4000000000LL, 1, 1, 0) == 7999999998000000000LL);
    assert(floor_sum(2, 3, -1, 0) == -1);
    assert(floor_sum(4294967295LL, 1, 1, -2147483647LL) == 0);
    assert(floor_sum(4294967295LL, 1, -1, 2147483647LL) == 0);
    for (ll m = 1; m <= 20; ++m) {
        for (ll a = -20; a <= 20; ++a) {
            for (ll b = -20; b <= 20; ++b) {
                for (ll n = 0; n <= 20; ++n) {
                    check(n, m, a, b);
                }
            }
        }
    }
    vector<ll> edge{LLONG_MIN, LLONG_MIN + 1, -1, 0, 1, LLONG_MAX};
    for (ll a : edge) {
        for (ll b : edge) {
            for (ll m : {1LL, 3LL, 4294967295LL, LLONG_MAX}) {
                for (ll n = 0; n <= 5; ++n) {
                    check(n, m, a, b);
                }
            }
        }
    }
    ll length = 1LL << 62;
    __int128 expected = (__int128(17) * (length - 1) / 2 + LLONG_MIN) * length + length / 2;
    assert(floor_sum<__int128>(length, 1, 17, LLONG_MIN) == expected);
    for (ll m : {(1LL << 32) - 1, 1LL << 32, (1LL << 32) + 1, LLONG_MAX}) {
        for (ll a : {0LL, 1LL, m / 2, m - 1, -m + 1, LLONG_MAX}) {
            ll g = gcd(a, m);
            for (ll b : {LLONG_MIN, -1LL, 0LL, m - 1, LLONG_MAX}) {
                ll rem = b % g;
                if (rem < 0) rem += g;
                __int128 sum = (__int128(a) * (m - 1) - (m - g)) / 2 + b - rem;
                assert(floor_sum<__int128>(m, m, a, b) == sum);
                assert(floor_sum<mint>(m, m, a, b) == mint(sum));
                assert(floor_sum<dynamic_mint>(m, m, a, b) == dynamic_mint(sum));
            }
        }
    }
    mt19937_64 rng(85);
    for (int tc = 0; tc < 10000; ++tc) {
        ll n = rng() % 50, m = 1 + rng() % 4294967295ULL;
        ll a = (ll)(rng() & LLONG_MAX), b = (ll)(rng() & LLONG_MAX);
        if (rng() & 1) a = -a;
        if (rng() & 1) b = -b;
        check(n, m, a, b);
    }
}

int main() {
    self_check();
}
