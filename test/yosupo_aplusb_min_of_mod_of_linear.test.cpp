#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../math/integer/min_of_mod_of_linear.cpp"

inline __int128 sum_floor(__int128 n, __int128 m, __int128 a, __int128 b) {
    __int128 ans = 0;
    while (true) {
        ans += n * (n - 1) / 2 * (a / m) + n * (b / m);
        a %= m;
        b %= m;
        __int128 y = a * n + b;
        if (y < m) return ans;
        n = y / m;
        b = y % m;
        swap(a, m);
    }
}

inline ll binary_search_min(ll n, ll m, ll a, ll b) {
    __int128 base = sum_floor(n, m, a, b);
    ll lo = -1, hi = m - 1;
    while (hi - lo > 1) {
        ll mid = lo + (hi - lo) / 2;
        __int128 greater = sum_floor(n, m, a, (__int128)b + m - 1 - mid) - base;
        if (greater < n) hi = mid;
        else lo = mid;
    }
    return hi;
}

inline void check_large(ll n, ll m, ll a, ll b) {
    auto [value, x] = min_of_mod_of_linear_with_index(n, m, a, b);
    assert(value == binary_search_min(n, m, a, b));
    assert(value == min_of_mod_of_linear(n, m, a, b));
    assert(0 <= x && x < n && x < m / gcd(a, m));
    assert(((__int128)a * x + b) % m == value);
}

inline void self_check() {
    assert(min_of_mod_of_linear_with_index(10, 12, 8, 10) == make_pair(2LL, 2LL));
    assert(min_of_mod_of_linear_with_index(LLONG_MAX, LLONG_MAX, 1, 1) == make_pair(0LL, LLONG_MAX - 1));
    for (ll m = 1; m <= 50; ++m) {
        for (ll a = 0; a < m; ++a) {
            for (ll b = 0; b < m; ++b) {
                pair<ll, ll> expected{m, 0};
                for (ll n = 1; n <= 60; ++n) {
                    expected = min(expected, make_pair((a * (n - 1) + b) % m, n - 1));
                    assert(min_of_mod_of_linear(n, m, a, b) == expected.first);
                    assert(min_of_mod_of_linear_with_index(n, m, a, b) == expected);
                }
            }
        }
    }
    mt19937_64 rng(125);
    for (int tc = 0; tc < 100000; ++tc) {
        ll m = 1 + rng() % LLONG_MAX, a = rng() % m, b = rng() % m;
        ll n = 1 + rng() % 100;
        pair<ll, ll> expected{m, 0};
        for (ll x = 0; x < n; ++x) {
            expected = min(expected, make_pair((ll)(((__int128)a * x + b) % m), x));
        }
        assert(min_of_mod_of_linear(n, m, a, b) == expected.first);
        assert(min_of_mod_of_linear_with_index(n, m, a, b) == expected);
        assert(min_of_mod_of_linear(LLONG_MAX, m, a, b) == b % gcd(a, m));
    }
    for (ll m : {1LL, 2LL, 4294967295LL, LLONG_MAX - 1, LLONG_MAX}) {
        for (ll a : {0LL, m / 2, m - 1}) {
            for (ll b : {0LL, m / 2, m - 1}) {
                for (ll n : {1LL, 2LL, LLONG_MAX / 2, LLONG_MAX}) {
                    check_large(n, m, a, b);
                }
            }
        }
    }
    for (ll a = 1, m = 2; ; ) {
        for (ll b : {a - 1, a, m - 1}) {
            check_large(a, m, a, b);
            check_large(m - 1, m, a, b);
            check_large(LLONG_MAX, m, a, b);
        }
        if (a > LLONG_MAX - m) break;
        ll next = a + m;
        a = m;
        m = next;
    }
    for (int tc = 0; tc < 1000; ++tc) {
        ll n = 1 + rng() % LLONG_MAX, m = 1 + rng() % LLONG_MAX;
        ll a = rng() % m, b = rng() % m;
        check_large(n, m, a, b);
    }
}

int main() {
    self_check();
}
