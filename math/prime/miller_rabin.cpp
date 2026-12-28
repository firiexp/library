#ifndef FIRIEXP_LIBRARY_MATH_PRIME_MILLER_RABIN_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_MILLER_RABIN_CPP

#include "../internal/montgomery.cpp"

namespace miller_rabin_detail {

using U64 = unsigned long long;

inline constexpr unsigned bases[] = {2, 7, 61};
inline constexpr unsigned full[] = {2, 325, 9375, 28178, 450775, 9780504, 1795265022};

template<int K, class U, bool Lazy>
inline bool group(const modular_detail::Montgomery<U, Lazy> &m, U d, int s, const unsigned *a) {
    U x[K], y[K];
    for (int i = 0; i < K; ++i) x[i] = y[i] = m.encode(a[i]);
    for (U b = d >> 1; b; b >>= 1) {
        for (U &v : y) v = m.mul(v, v);
        if (b & 1) for (int i = 0; i < K; ++i) x[i] = m.mul(x[i], y[i]);
    }
    for (U v : x) {
        if (m.is_one(v)) continue;
        int k = 1;
        while (m.normalize(v) != m.mod - m.one) {
            if (k++ >= s) return false;
            v = m.mul(v, v);
        }
    }
    return true;
}

template<class U, bool Lazy, int N>
inline bool check(U n, U d, int s, const unsigned (&test)[N]) {
    const modular_detail::Montgomery<U, Lazy> m(n);
    return group<1>(m, d, s, test) && group<N - 1>(m, d, s, test + 1);
}

inline bool prime(U64 n) {
    if (n <= 31) {
        return n == 2 || n == 3 || n == 5 || n == 7 || n == 11 || n == 13
            || n == 17 || n == 19 || n == 23 || n == 29 || n == 31;
    }
    if (!(n & 1) || n % 3 == 0 || n % 5 == 0 || n % 7 == 0 || n % 11 == 0
        || n % 13 == 0 || n % 17 == 0 || n % 19 == 0 || n % 23 == 0
        || n % 29 == 0 || n % 31 == 0) return false;
    if (n < 37 * 37) return true;
#if defined(__GNUC__) || defined(__clang__)
    int s = __builtin_ctzll(n - 1);
#else
    int s = 1;
    while (!(((n - 1) >> s) & 1)) ++s;
#endif
    U64 d = (n - 1) >> s;
    if (n < (1U << 30)) return check<unsigned, true>(n, d, s, bases);
    if (n < (1ULL << 32)) return check<unsigned, false>(n, d, s, bases);
    if (n < 4759123141ULL) return check<U64, true>(n, d, s, bases);
    if (n < (1ULL << 62)) return check<U64, true>(n, d, s, full);
    return check<U64, false>(n, d, s, full);
}

}

template<class T>
inline bool miller_rabin(T m) {
    if (m <= 1) return false;
    if constexpr (sizeof(T) > sizeof(unsigned long long)) assert(m < (1ULL << 63));
    unsigned long long n = m;
    assert(n < (1ULL << 63));
    return miller_rabin_detail::prime(n);
}

#endif

/**
 * @brief Miller-Rabin素数判定
 */
