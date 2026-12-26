#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_MIN_OF_MOD_OF_LINEAR_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_MIN_OF_MOD_OF_LINEAR_CPP

inline pair<ll, ll> min_of_mod_of_linear_with_index(ll n, ll m, ll a, ll b) {
    assert(1 <= n && 0 <= a && a < m && 0 <= b && b < m);
    ll x = 0, up = 1, down = 0;
    while (a && b) {
        if (m - a < a) {
            m -= a;
            down += up;
        } else {
            ll k = (m - max(0LL, b - a + 1)) / a;
            m -= k * a;
            down += k * up;
        }
        if (!m || down >= n - x) break;
        if (m <= b) {
            ll count = b / m;
            if (__int128(count) * down >= n - x) {
                ll steps = (n - 1 - x) / down;
                return {b - steps * m, x + steps * down};
            }
            x += count * down;
            b %= m;
        }
        up += (a / m) * down;
        a %= m;
    }
    return {b, x};
}

inline ll min_of_mod_of_linear(ll n, ll m, ll a, ll b) {
    assert(1 <= n && 0 <= a && a < m && 0 <= b && b < m);
    if (!a || !b || n == 1) return b;
    if (n >= m) {
        while (a) {
            ll r = m % a;
            m = a;
            a = r;
        }
        return b % m;
    }
    return min_of_mod_of_linear_with_index(n, m, a, b).first;
}

#endif

/**
 * @brief 一次式の剰余の最小値
 */
