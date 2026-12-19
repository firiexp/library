#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_DISCRETE_LOGARITHM_CPP

#include "../../datastructure/container/hash_map.cpp"

long long discrete_logarithm_mul(long long a, long long b, long long mod) {
    return (long long)((__int128_t)a * b % mod);
}

namespace discrete_logarithm_detail {
    template<class T, class Wide>
    long long search(T x, T y, T mod, T k, long long add) {
        auto multiply = [mod](T a, T b) { return (T)((Wide)a * b % mod); };
        long long entry_limit = std::max(2LL, (long long)std::sqrt((long double)mod) / 2);
        long long stride = (long long)std::sqrt((long double)entry_limit);
        long long width = entry_limit / (stride + 1) * stride;
        T step = 1;
        for (long long e = 1; e <= width; ++e) {
            step = multiply(step, x);
            if ((k == 1 ? step : multiply(k, step)) == y) return add + e;
            if (step == 1) return -1;
        }

        HashMap<T, std::uint32_t> baby;
        baby.reserve(entry_limit);
        constexpr std::uint32_t cycle_marker = UINT32_MAX;
        T stride_step = 1;
        for (long long i = 0; i < stride; ++i) stride_step = multiply(stride_step, x);
        T cur = k;
        for (long long q = 0; q < width; q += stride) {
            baby[cur] = cycle_marker;
            cur = multiply(cur, stride_step);
        }
        cur = y;
        for (long long q = 0; q < width; ++q) {
            baby[cur] = (std::uint32_t)q;
            cur = multiply(cur, x);
        }

        cur = multiply(k, step);
        long long blocks = (mod - 2) / width + 1;
        for (long long p = 2; p <= blocks; ++p) {
            cur = multiply(cur, step);
            if (auto q = baby.find(cur)) {
                if (*q == cycle_marker) return -1;
                return (long long)((__int128_t)p * width - *q + add);
            }
        }
        return -1;
    }
}

long long discrete_logarithm(long long x, long long y, long long mod) {
    if (mod == 1) return 0;
    x %= mod;
    y %= mod;
    if (x < 0) x += mod;
    if (y < 0) y += mod;
    if (y == 1) return 0;

    long long add = 0, k = 1;
    while (true) {
        long long g = std::gcd(x, mod);
        if (g == 1) break;
        if (y == k) return add;
        if (y % g != 0) return -1;
        y /= g;
        mod /= g;
        ++add;
        k = discrete_logarithm_mul(k, x / g, mod);
    }
    if (k == y) return add;
    if (std::gcd(y, mod) != 1) return -1;
    x %= mod;
    if (mod <= UINT32_MAX) {
        return discrete_logarithm_detail::search<std::uint32_t, std::uint64_t>(x, y, mod, k, add);
    }
    return discrete_logarithm_detail::search<long long, __int128_t>(x, y, mod, k, add);
}

#endif

/**
 * @brief 離散対数(Discrete Logarithm)
 */
