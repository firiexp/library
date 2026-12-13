#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular_equation/multiplicative_order.cpp"

ll direct(ll x, ll m) {
    ll y = 1;
    for (ll e = 1; e <= m; ++e) {
        y = (y * x % m + m) % m;
        if (y == 1 % m) return e;
    }
    return -1;
}

int main() {
    for (ll m = 1; m <= 200; ++m) {
        for (ll x = -2 * m; x <= 2 * m; ++x) {
            assert(multiplicative_order(x, m) == direct(x, m));
        }
    }
    assert(multiplicative_order(LLONG_MIN, 1) == 1);
    assert(multiplicative_order(LLONG_MIN, LLONG_MAX) == 2);
    assert(multiplicative_order(5, 1LL << 62) == (1LL << 60));
    for (ll m : {2305843009213693951LL, 9223372036854775783LL, 1LL << 62,
                 1000000007LL * 1000000009, 2147483647LL * 2147483647, LLONG_MAX}) {
        for (ll x : {LLONG_MIN, -10LL, -1LL, 0LL, 1LL, 3LL, 1000000007LL, LLONG_MAX}) {
            ll e = multiplicative_order(x, m);
            if (gcd(x % m, m) != 1) {
                assert(e == -1);
                continue;
            }
            assert(e > 0 && pow_(x, e, m) == 1);
            for (ll p : prime_factor(e)) assert(pow_(x, e / p, m) != 1);
        }
    }
}
