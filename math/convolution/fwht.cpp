#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_FWHT_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_FWHT_CPP

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

namespace fwht_detail {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

__attribute__((target("avx2"))) inline void butterfly(__m256i &x, __m256i &y, __m256i m) {
    auto a = _mm256_add_epi32(x, y), b = _mm256_sub_epi32(x, y);
    x = _mm256_min_epu32(a, _mm256_sub_epi32(a, m));
    y = _mm256_min_epu32(b, _mm256_add_epi32(b, m));
}

template<class T>
__attribute__((target("avx2"))) size_t transform_mod(T *v, size_t n, size_t k, unsigned mod) {
    __m256i m = _mm256_set1_epi32(mod);
    for (; k <= n / 4; k *= 4) {
        for (size_t i = 0; i < n; i += 4 * k) {
            for (size_t j = i; j < i + k; j += 8) {
                auto a = _mm256_loadu_si256((const __m256i *)(v + j));
                auto b = _mm256_loadu_si256((const __m256i *)(v + j + k));
                auto c = _mm256_loadu_si256((const __m256i *)(v + j + 2 * k));
                auto d = _mm256_loadu_si256((const __m256i *)(v + j + 3 * k));
                butterfly(a, b, m);
                butterfly(c, d, m);
                butterfly(a, c, m);
                butterfly(b, d, m);
                _mm256_storeu_si256((__m256i *)(v + j), a);
                _mm256_storeu_si256((__m256i *)(v + j + k), b);
                _mm256_storeu_si256((__m256i *)(v + j + 2 * k), c);
                _mm256_storeu_si256((__m256i *)(v + j + 3 * k), d);
            }
        }
    }
    return k;
}
#endif

template<bool Half, class T>
inline void butterfly(T &a, T &b) {
    T x = a, y = b;
    if constexpr (Half) {
        a = (x + y) >> 1;
        b = (x - y) >> 1;
    } else {
        a = x + y;
        b = x - y;
    }
}

template<bool Half, class T>
void transform(T *v, size_t n) {
    size_t k = 1;
    for (; k <= n / 4; k *= 4) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
        if constexpr (!Half && mod && mod <= (1U << 31) && sizeof(T) == 4) {
            if (k == 16 && __builtin_cpu_supports("avx2")) {
                k = transform_mod(v, n, k, mod);
                break;
            }
        }
#endif
        for (size_t i = 0; i < n; i += 4 * k) {
            for (size_t j = i; j < i + k; ++j) {
                T a = v[j], b = v[j + k], c = v[j + 2 * k], d = v[j + 3 * k];
                butterfly<Half>(a, b);
                butterfly<Half>(c, d);
                butterfly<Half>(a, c);
                butterfly<Half>(b, d);
                v[j] = a;
                v[j + k] = b;
                v[j + 2 * k] = c;
                v[j + 3 * k] = d;
            }
        }
    }
    if (k < n) {
        for (size_t i = 0; i < k; ++i) butterfly<Half>(v[i], v[i + k]);
    }
}

inline size_t padded_size(size_t len) {
    size_t n = 1;
    while (n < len) n <<= 1;
    return n;
}

template<class T>
auto inverse(T *v, size_t n, int) -> decltype(T(1).inv(), void()) {
    transform<false>(v, n);
    T inverse_size = T(n).inv();
    for (size_t i = 0; i < n; ++i) v[i] *= inverse_size;
}

template<class T>
void inverse(T *v, size_t n, long) {
    transform<true>(v, n);
}
}

template<class T>
void fwht(vector<T> &v) {
    v.resize(fwht_detail::padded_size(v.size()));
    fwht_detail::transform<false>(v.data(), v.size());
}

template<class T>
void ifwht(vector<T> &v) {
    v.resize(fwht_detail::padded_size(v.size()));
    fwht_detail::inverse(v.data(), v.size(), 0);
}

template<class T>
vector<T> xor_convolution(vector<T> a, vector<T> b) {
    size_t n = fwht_detail::padded_size(max(a.size(), b.size()));
    if (a.empty() || b.empty()) return vector<T>(n);
    size_t m = a.size();
    a.resize(n);
    if (b.size() == 1) {
        for (size_t i = 0; i < m; ++i) a[i] *= b[0];
        return a;
    }
    if (m == 1) {
        T x = a[0];
        for (size_t i = 0; i < b.size(); ++i) {
            a[i] = x;
            a[i] *= b[i];
        }
        return a;
    }
    b.resize(n);
    fwht_detail::transform<false>(a.data(), n);
    fwht_detail::transform<false>(b.data(), n);
    for (size_t i = 0; i < n; ++i) a[i] *= b[i];
    fwht_detail::inverse(a.data(), n, 0);
    return a;
}

#endif

/**
 * @brief 高速Walsh-Hadamard変換(FWHT)
 */
