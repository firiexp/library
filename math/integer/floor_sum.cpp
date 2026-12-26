#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_FLOOR_SUM_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_FLOOR_SUM_CPP

namespace floor_sum_detail {
inline ll normalize(ll &x, ll m) {
    ll q = x / m;
    x %= m;
    if (x < 0) {
        x += m;
        --q;
    }
    return q;
}

template<class U, class Wide>
inline Wide reduced(U n, U m, U a, U b) {
    Wide sum = 0;
    for (;;) {
        Wide y = Wide(a) * n + b;
        if (y < m) return sum;
        n = U(y / m);
        b = U(y % m);
        sum += Wide(n) * (n - 1) / 2 * (m / a) + Wide(n) * (b / a);
        b %= a;
        U next = m % a;
        m = a;
        a = next;
    }
}
}

template<class T = ll>
inline T floor_sum(ll n, ll m, ll a, ll b) {
    assert(n >= 0 && m > 0);
    using Sum = std::conditional_t<std::is_integral_v<T> || std::is_same_v<T, __int128>,
                                   unsigned __int128, T>;
    Sum ans = 0;
    if (a < 0 || a >= m) ans += Sum(__int128(n) * (n - 1) / 2) * Sum(floor_sum_detail::normalize(a, m));
    if (b < 0 || b >= m) ans += Sum(n) * Sum(floor_sum_detail::normalize(b, m));
    if ((n | m) < (1LL << 32)) {
        ans += Sum(floor_sum_detail::reduced<unsigned, unsigned long long>(n, m, a, b));
    } else {
        ans += Sum(floor_sum_detail::reduced<unsigned long long, unsigned __int128>(n, m, a, b));
    }
    return T(ans);
}

#endif

/**
 * @brief Floor Sum
 */
