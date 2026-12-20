#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP

#include "../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>

template<unsigned Mod>
struct NttRadix4 {
    static_assert(Mod < (1U << 30) && (Mod & 1));

    static constexpr unsigned inverse() {
        unsigned x = Mod;
        for (int i = 0; i < 5; ++i) x *= 2 - Mod * x;
        return x;
    }

    using V = __m256i;
    __attribute__((target("avx2")))
    static V reduce(V x, unsigned m = 2 * Mod) {
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(m)));
    }

    __attribute__((target("avx2")))
    static V add(V a, V b) {
        return reduce(_mm256_add_epi32(a, b));
    }

    __attribute__((target("avx2")))
    static V sub(V a, V b) {
        return reduce(_mm256_add_epi32(_mm256_sub_epi32(a, b), _mm256_set1_epi32(2 * Mod)));
    }

    __attribute__((target("avx2")))
    static V multiply_broadcast(V x, V y) {
        V mod = _mm256_set1_epi32(Mod);
        V even = _mm256_mul_epu32(x, y);
        V odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), y);
        V lo = _mm256_blend_epi32(even, _mm256_slli_epi64(odd, 32), 0xaa);
        V q = _mm256_mullo_epi32(lo, _mm256_set1_epi32(inverse()));
        V hi = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
        V qe = _mm256_mul_epu32(q, mod);
        V qo = _mm256_mul_epu32(_mm256_srli_epi64(q, 32), mod);
        V correction = _mm256_blend_epi32(_mm256_srli_epi64(qe, 32), qo, 0xaa);
        return _mm256_sub_epi32(_mm256_add_epi32(hi, mod), correction);
    }

    template<bool Inverse, class Mint>
    __attribute__((target("avx2")))
    static void stage(Mint *a, int n, int p, const Mint *rate, Mint imag) {
        static_assert(sizeof(Mint) == 4);
        Mint rot = 1, base = (1ULL << 32) % Mod;
        V unit = _mm256_set1_epi32((imag * base).val);
        bool finish = Inverse ? p >= n / 8 : p < 32;
        for (int s = 0; s < n / (4 * p); ++s) {
            Mint r = rot * base;
            V w1 = _mm256_set1_epi32(r.val);
            r *= rot;
            V w2 = _mm256_set1_epi32(r.val);
            r *= rot;
            V w3 = _mm256_set1_epi32(r.val);
            for (int i = 0; i < p; i += 8) {
                V x = _mm256_loadu_si256((const V *)(a + i));
                V y = _mm256_loadu_si256((const V *)(a + i + p));
                V z = _mm256_loadu_si256((const V *)(a + i + 2 * p));
                V t = _mm256_loadu_si256((const V *)(a + i + 3 * p));
                if constexpr (Inverse) {
                    V u = add(x, y), v = sub(x, y);
                    V w = add(z, t), h = multiply_broadcast(sub(z, t), unit);
                    x = add(u, w);
                    y = multiply_broadcast(add(v, h), w1);
                    z = multiply_broadcast(sub(u, w), w2);
                    t = multiply_broadcast(sub(v, h), w3);
                } else {
                    y = multiply_broadcast(y, w1);
                    z = multiply_broadcast(z, w2);
                    t = multiply_broadcast(t, w3);
                    V u = add(x, z), v = sub(x, z);
                    V w = add(y, t), h = multiply_broadcast(sub(y, t), unit);
                    x = add(u, w);
                    y = sub(u, w);
                    z = add(v, h);
                    t = sub(v, h);
                }
                if (finish) {
                    x = reduce(x, Mod);
                    y = reduce(y, Mod);
                    z = reduce(z, Mod);
                    t = reduce(t, Mod);
                }
                _mm256_storeu_si256((V *)(a + i), x);
                _mm256_storeu_si256((V *)(a + i + p), y);
                _mm256_storeu_si256((V *)(a + i + 2 * p), z);
                _mm256_storeu_si256((V *)(a + i + 3 * p), t);
            }
            a += 4 * p;
            if (s + 1 < n / (4 * p)) rot *= rate[__builtin_ctz(~(unsigned)s)];
        }
    }
};
#endif

#endif

/**
 * @brief NTT の基数 4 バタフライ
 */
