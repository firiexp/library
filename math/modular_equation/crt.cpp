#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_CRT_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_CRT_CPP

#include "../integer/extgcd.cpp"

inline pair<ll, ll> CRT(const vector<pair<ll, ll>> &a) {
#ifndef NDEBUG
    ll lcm = 1;
    for (auto &e : a) {
        assert(e.second > 0);
        ll k = e.second / std::gcd(lcm, e.second);
        assert(lcm <= std::numeric_limits<ll>::max() / k);
        lcm *= k;
    }
#endif
    ll R = 0, M = 1;
    for (auto [r, m] : a) {
        if (m == 1) continue;
        if (r < 0 || r >= m) {
            r %= m;
            if (r < 0) r += m;
        }
        if (M == 1) {
            R = r;
            M = m;
            continue;
        }
        if (M == m) {
            if (R != r) return {};
            continue;
        }
        if (M < m) {
            swap(r, R);
            swap(m, M);
        }
        ll t = M % m;
        if (!t) {
            if (R % m != r) return {};
            continue;
        }
        ll p, q;
        ll g = extgcd(t, m, p, q), diff = r - R;
        if (g > 1) {
            if (diff % g) return {};
            diff /= g;
            m /= g;
        }
        ll x = diff * p % m;
        if (x < 0) x += m;
        R += x * M;
        M *= m;
    }
    return {R, M};
}

#endif

/**
 * @brief 中国剰余定理(Chinese Remainder Theorem)
 */
