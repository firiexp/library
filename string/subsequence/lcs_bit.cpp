#ifndef FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_LCS_BIT_CPP
#define FIRIEXP_LIBRARY_STRING_SUBSEQUENCE_LCS_BIT_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace lcs_bit_detail {
using Word = unsigned long long;
static_assert(numeric_limits<Word>::digits == 64);
static_assert(numeric_limits<unsigned char>::digits == 8);

inline void update_scalar_tail(Word *dp, const Word *p, int size, Word borrow) {
    for (int j = 0; j < size; ++j) {
        Word d = dp[j], x = d | p[j], y = p[j] & ~d;
        dp[j] = x & (d - y - borrow);
        borrow = (d < y) | ((d == y) & borrow);
    }
}

inline void update_scalar(Word *dp, const Word *p, int size) {
    update_scalar_tail(dp, p, size, 0);
}

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("avx2,popcnt"))) inline void update_avx2(Word *dp, const Word *p, int size) {
    const __m256i sign = _mm256_set1_epi64x(numeric_limits<long long>::min());
    const __m256i bits = _mm256_setr_epi64x(1, 2, 4, 8);
    Word borrow = 0;
    int j = 0;
    for (; j + 4 <= size; j += 4) {
        __m256i d = _mm256_loadu_si256((const __m256i *)(dp + j));
        __m256i match = _mm256_loadu_si256((const __m256i *)(p + j));
        __m256i x = _mm256_or_si256(d, match);
        __m256i y = _mm256_andnot_si256(d, match);
        unsigned g = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(
            _mm256_xor_si256(y, sign), _mm256_xor_si256(d, sign))));
        unsigned prop = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpeq_epi64(d, y)));
        unsigned incoming = (prop + (g << 1) + borrow) ^ prop;
        borrow = incoming >> 4;
        __m256i mask = _mm256_cmpeq_epi64(_mm256_and_si256(_mm256_set1_epi64x(incoming), bits), bits);
        __m256i z = _mm256_add_epi64(_mm256_sub_epi64(d, y), mask);
        _mm256_storeu_si256((__m256i *)(dp + j), _mm256_and_si256(z, x));
    }
    update_scalar_tail(dp + j, p + j, size - j, borrow);
}

__attribute__((target("avx2,popcnt,avx512f"))) inline void update_avx512(Word *dp, const Word *p, int size) {
    const __m512i one = _mm512_set1_epi64(1);
    Word borrow = 0;
    int j = 0;
    for (; j + 8 <= size; j += 8) {
        __m512i d = _mm512_loadu_si512(dp + j);
        __m512i match = _mm512_loadu_si512(p + j);
        __m512i x = _mm512_or_si512(d, match);
        __m512i y = _mm512_andnot_si512(d, match);
        unsigned g = _mm512_cmp_epu64_mask(d, y, _MM_CMPINT_LT);
        unsigned prop = _mm512_cmp_epu64_mask(d, y, _MM_CMPINT_EQ);
        unsigned incoming = (prop + (g << 1) + borrow) ^ prop;
        borrow = incoming >> 8;
        __m512i z = _mm512_sub_epi64(d, y);
        z = _mm512_mask_sub_epi64(z, incoming, z, one);
        _mm512_storeu_si512(dp + j, _mm512_and_si512(z, x));
    }
    update_scalar_tail(dp + j, p + j, size - j, borrow);
}

inline int backend() {
    static const int result = [] {
        if (!FIRIEXP_SIMD_HAS_AVX2() || !FIRIEXP_SIMD_HAS_POPCNT()) return 0;
        return FIRIEXP_SIMD_HAS_AVX512F() ? 2 : 1;
    }();
    return result;
}
#endif

struct Rows {
    vector<Word> mask;
    vector<Word> dp;

    template<class Text, class Pattern>
    void compute(Text first, Text last, Pattern pattern, int width) {
        if (width <= 64) {
            Word matches[256]{};
            for (int j = 0; j < width; ++j) matches[(unsigned char)pattern[j]] |= 1ULL << j;
            Word d = 0;
            for (auto it = first; it != last; ++it) {
                Word p = matches[(unsigned char)*it];
                d = (d | p) & (d - (p & ~d));
            }
            dp.assign(1, d);
            return;
        }
        int words = (width - 1) / 64 + 1;
        constexpr size_t missing = numeric_limits<size_t>::max();
        size_t offset[256];
        fill(offset, offset + 256, missing);
        size_t mask_size = 0;
        for (int j = 0; j < width; ++j) {
            size_t &start = offset[(unsigned char)pattern[j]];
            if (start == missing) {
                start = mask_size;
                mask_size += words;
            }
        }
        mask.assign(mask_size, 0);
        for (int j = 0; j < width; ++j) {
            size_t start = offset[(unsigned char)pattern[j]];
            mask[start + j / 64] |= 1ULL << (j % 64);
        }
        dp.assign(words, 0);
        auto apply = [&](auto update) {
            for (auto it = first; it != last; ++it) {
                size_t start = offset[(unsigned char)*it];
                if (start != missing) update(dp.data(), mask.data() + start, words);
            }
        };
#if FIRIEXP_HAS_X86_SIMD
        if (words >= 8 && backend()) {
            if (backend() == 2) apply(update_avx512);
            else apply(update_avx2);
            return;
        }
#endif
        apply(update_scalar);
    }
};
}

inline int LCS_bit(const string &a, const string &b) {
    const string &s = a.size() >= b.size() ? a : b;
    const string &t = a.size() >= b.size() ? b : a;
    if (t.empty()) return 0;
    assert(t.size() <= size_t(numeric_limits<int>::max()));
    lcs_bit_detail::Rows rows;
    rows.compute(s.begin(), s.end(), t.begin(), t.size());
    int ans = 0;
    for (auto word : rows.dp) ans += __builtin_popcountll(word);
    return ans;
}

#endif

/**
 * @brief LCS(bitset)
 */
