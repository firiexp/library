#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_POW_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_POW_CPP

#include "../internal/montgomery.cpp"

namespace modular_detail {
inline U64 pow32(U64 x, U64 n, unsigned m) {
    U64 inv = ~0ULL / m + 1;
    auto reduce = [&](U64 z) {
        U64 t = high(z, inv) * m;
        return z < t ? z - t + m : z - t;
    };
    U64 y = 1;
    while (n > 1) {
        y ^= (reduce(x * y) ^ y) & -(n & 1);
        x = reduce(x * x);
        n >>= 1;
    }
    return reduce(x * y);
}

inline U64 pow64(U64 x, U64 n, U64 m) {
    if (m <= ~0U) return pow32(x, n, m);
#ifdef __SIZEOF_INT128__
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(FIRIEXP_DISABLE_ASM)
    constexpr U64 direct_limit = 1U << 18;
#else
    constexpr U64 direct_limit = 16;
#endif
    if (n < direct_limit) {
        auto mul = [m](U64 a, U64 b) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(FIRIEXP_DISABLE_ASM)
            U64 lo = a * b, hi = high(a, b);
            __asm__ volatile ("div{q} %2" : "+a"(lo), "+d"(hi) : "r"(m) : "cc");
            return hi;
#else
            return U64(static_cast<unsigned __int128>(a) * b % m);
#endif
        };
        U64 y = 1;
        while (n > 1) {
            if (n & 1) y = mul(x, y);
            x = mul(x, x);
            n >>= 1;
        }
        return y == 1 ? x : mul(x, y);
    }
#endif
    if (m & 1) {
        Montgomery<U64> c(m);
        return c.decode(c.power(c.encode(x), n));
    }
    U64 mask = (m & -m) - 1, lo = 0;
    if ((x & 1) || n < 64) {
        lo = 1;
        U64 k = x & 1 ? n & (mask >> 1) : n;
        for (U64 a = x; k; a *= a, k >>= 1) if (k & 1) lo *= a;
    }
    U64 d = m / (mask + 1);
    if (d == 1) return lo & mask;
    Montgomery<U64> c(d);
    U64 z = c.decode(c.power(c.encode(x), n));
    return z + d * (((lo - z) * c.inv) & mask);
}

template<class T>
inline T mul_wide(T a, T b, T m) {
    T r = 0;
    while (b) {
        if (b & 1) r = r >= m - a ? r - (m - a) : r + a;
        a = a >= m - a ? a - (m - a) : a + a;
        b >>= 1;
    }
    return r;
}
}

template<class T>
inline T pow_(T x, T n, T M) {
    assert(n >= 0 && M > 0);
    if (M == 1) return 0;
    if (!n) return 1;
    if (x < 0 || x >= M) {
        x %= M;
        if (x < 0) x += M;
    }
    if (x < 2 || n == 1) return x;
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
        return modular_detail::pow64(x, n, M);
    } else {
        T r = 1;
        while (n) {
            if (n & 1) r = modular_detail::mul_wide(r, x, M);
            x = modular_detail::mul_wide(x, x, M);
            n >>= 1;
        }
        return r;
    }
}

/**
 * @brief 繰り返し二乗法
 */

#endif
