#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_BITWISE_TRANSFORM_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_BITWISE_TRANSFORM_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace bitwise_transform_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

#if FIRIEXP_HAS_X86_SIMD
template<bool Inverse>
__attribute__((target("avx2"))) inline __m256i combine(__m256i x, __m256i y, __m256i m) {
    auto z = Inverse ? _mm256_sub_epi32(x, y) : _mm256_add_epi32(x, y);
    auto alt = Inverse ? _mm256_add_epi32(z, m) : _mm256_sub_epi32(z, m);
    return _mm256_min_epu32(z, alt);
}

template<bool Inverse, bool Superset = false, class T>
__attribute__((target("avx2"))) void transform_avx2(T *a, int n, unsigned mod) {
    const __m256i m = _mm256_set1_epi32(mod);
    for (int end = 8; end <= n; end += 8) {
        auto p = (__m256i *)(a + end - 8);
        auto x = _mm256_loadu_si256(p);
        if constexpr (Superset) {
            x = combine<Inverse>(x, _mm256_srli_epi64(x, 32), m);
            x = combine<Inverse>(x, _mm256_srli_si256(x, 8), m);
            x = combine<Inverse>(x, _mm256_permute2x128_si256(x, x, 0x81), m);
        } else {
            x = combine<Inverse>(x, _mm256_slli_epi64(x, 32), m);
            x = combine<Inverse>(x, _mm256_slli_si256(x, 8), m);
            x = combine<Inverse>(x, _mm256_permute2x128_si256(x, x, 0x08), m);
        }
        _mm256_storeu_si256(p, x);
        for (int step = 8; step < (end & -end); step *= 2) {
            for (int i = end - step; i < end; i += 8) {
                auto dst = (__m256i *)(a + (Superset ? i - step : i));
                auto src = (const __m256i *)(a + (Superset ? i : i - step));
                auto z = combine<Inverse>(_mm256_loadu_si256(dst), _mm256_loadu_si256(src), m);
                _mm256_storeu_si256(dst, z);
            }
        }
    }
}
#endif

template<bool Inverse, bool Superset, class T>
void transform(vector<T> &v) {
    int n = 1;
    while (n < (int)v.size()) n *= 2;
    v.resize(n);
#if FIRIEXP_HAS_X86_SIMD
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod > 0 && mod <= (1U << 31) && sizeof(T) == 4 && is_trivially_copyable_v<T>) {
        if (n >= 8 && FIRIEXP_SIMD_HAS_AVX2()) {
            transform_avx2<Inverse, Superset>(v.data(), n, mod);
            return;
        }
    }
#endif
    for (int step = 1; step < n; step *= 2) {
        for (int block = 0; block < n; block += 2 * step) {
            int dst = Superset ? block : block + step;
            int src = Superset ? block + step : block;
            for (int j = 0; j < step; ++j) {
                if constexpr (Inverse) v[dst + j] -= v[src + j];
                else v[dst + j] += v[src + j];
            }
        }
    }
}
}

#endif

/**
 * @brief 部分集合と上位集合のゼータ変換・メビウス変換
 */
