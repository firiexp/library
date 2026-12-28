#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_LCM_TRANSFORM_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_LCM_TRANSFORM_CPP

#include "../prime/get_prime.cpp"

namespace lcm_transform_detail {
template<bool Inverse, class T>
inline void blocked(vector<T> &v, const vector<int> &primes, int n,
                    vector<int>::const_iterator first, int tiles) {
    auto large = first;
    while (large != primes.end() && (*large < 4096 || 1LL * (*large) * (*large) <= n)) ++large;
    vector<T> tmp(n / *first + 1);
    int hi = n;
    for (int tile = tiles - 1; tile >= 0; --tile) {
        int lo = int(1LL * tile * n / tiles);
        int m = hi / *first;
        T *src = v.data();
        if (lo) {
            assert(m <= lo);
            src = tmp.data();
            copy_n(v.data() + 1, m, src + 1);
        }
        for (auto it = first; it != large; ++it) {
            int p = *it, l = lo / p, r = hi / p;
            if constexpr (Inverse) {
                for (int i = r; i > l; --i) v[i * p] -= src[i];
                if (lo) for (int i = m / p; i > 0; --i) src[i * p] -= src[i];
            } else {
                if (lo) for (int i = 1; i <= m / p; ++i) src[i * p] += src[i];
                for (int i = l + 1; i <= r; ++i) v[i * p] += src[i];
            }
        }
        if (large != primes.end()) {
            auto end = primes.end();
            int limit = hi / *large;
            for (int i = 1; i <= limit; ++i) {
                end = upper_bound(large, end, hi / i);
                auto left = lo ? upper_bound(large, end, lo / i) : large;
                for (auto it = left; it != end; ++it) {
                    if constexpr (Inverse) v[i * (*it)] -= src[i];
                    else v[i * (*it)] += src[i];
                }
            }
        }
        hi = lo;
    }
}

template<bool Inverse, class T>
inline void transform(vector<T> &v, const vector<int> &primes, int n) {
    constexpr bool can_block = is_default_constructible_v<T> && is_copy_assignable_v<T>;
    bool wide = sizeof(T) > 4 && n >= (1 << 21);
    int tiles = min(128, (n >> (wide ? 20 : 18)) + 1);
    int cutoff = tiles * (wide ? 2 : 6);
    auto last = can_block && tiles > 1 ? lower_bound(primes.begin(), primes.end(), cutoff) : primes.end();
    for (auto it = primes.begin(); it != last; ++it) {
        int p = *it, limit = n / p;
        if constexpr (Inverse) {
            for (int i = limit; i > 0; --i) v[i * p] -= v[i];
        } else {
            for (int i = 1; i <= limit; ++i) v[i * p] += v[i];
        }
    }
    if constexpr (can_block) {
        if (last != primes.end()) blocked<Inverse>(v, primes, n, last, tiles);
    }
}
}

template<class T>
inline void lcm_transform(vector<T> &v) {
    if (v.size() <= 2) return;
    assert(v.size() - 1 <= size_t(numeric_limits<int>::max()));
    int n = int(v.size() - 1);
    lcm_transform_detail::transform<false>(v, get_prime(n), n);
}

template<class T>
inline void lcm_itransform(vector<T> &v) {
    if (v.size() <= 2) return;
    assert(v.size() - 1 <= size_t(numeric_limits<int>::max()));
    int n = int(v.size() - 1);
    lcm_transform_detail::transform<true>(v, get_prime(n), n);
}

template<class T>
inline vector<T> lcm_convolution(const vector<T> &a, const vector<T> &b, int limit) {
    assert(limit >= 0);
    vector<T> result(size_t(limit) + 1);
    if (!limit || a.size() <= 1 || b.size() <= 1) return result;
    int l = int(min(a.size() - 1, size_t(limit))), r = int(min(b.size() - 1, size_t(limit)));
    if (min(l, r) == 1) {
        for (unsigned i = 1; i <= unsigned(max(l, r)); ++i) {
            result[i] = a[l == 1 ? 1 : i];
            result[i] *= b[r == 1 ? 1 : i];
        }
        return result;
    }
    int n = int(min(1LL * limit, 1LL * l * r));
    auto primes = get_prime(n);
    copy_n(a.begin() + 1, l, result.begin() + 1);
    lcm_transform_detail::transform<false>(result, primes, n);
    if (&a == &b) {
        for (unsigned i = 1; i <= unsigned(n); ++i) {
            T value{};
            value = result[i];
            result[i] *= value;
        }
    } else {
        vector<T> other(size_t(n) + 1);
        copy_n(b.begin() + 1, r, other.begin() + 1);
        lcm_transform_detail::transform<false>(other, primes, n);
        for (unsigned i = 1; i <= unsigned(n); ++i) result[i] *= other[i];
    }
    lcm_transform_detail::transform<true>(result, primes, n);
    return result;
}

#endif

/**
 * @brief 約数の総和変換とLCM畳み込み
 */
