#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_INTERNAL_BITSET_SHIFT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_INTERNAL_BITSET_SHIFT_CPP

#include "../../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>

namespace bitset_shift_detail {
using Word = unsigned long long;
inline constexpr int threshold_words = 16;
inline constexpr int assign_threshold_words = 128;
enum class Operation { Assign, Or, Xor };

template<Operation Op, class T>
inline void store(T *dst, T value) {
    if constexpr (Op == Operation::Or) value |= *dst;
    if constexpr (Op == Operation::Xor) value ^= *dst;
    *dst = value;
}

template<Operation Op>
__attribute__((target("avx2"))) inline void store_vector(Word *dst, __m256i value) {
    if constexpr (Op != Operation::Assign) {
        auto old = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(dst));
        if constexpr (Op == Operation::Or) value = _mm256_or_si256(old, value);
        else value = _mm256_xor_si256(old, value);
    }
    _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst), value);
}

template<bool Left, Operation Op>
__attribute__((target("avx2"))) inline void shift_avx2(Word *data, int words, int block, int rem) {
    const auto k = _mm_cvtsi32_si128(rem);
    const auto h = _mm_cvtsi32_si128(64 - rem);
    int count = words - block - 1;
    int done = 0;
#pragma GCC unroll 4
    for (; done + 4 <= count; done += 4) {
        auto dst = data + (Left ? words - done - 4 : done);
        auto src = dst + (Left ? -block : block);
        auto main = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src));
        auto carry = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src + (Left ? -1 : 1)));
        auto value = Left ? _mm256_or_si256(_mm256_sll_epi64(main, k), _mm256_srl_epi64(carry, h))
                          : _mm256_or_si256(_mm256_srl_epi64(main, k), _mm256_sll_epi64(carry, h));
        store_vector<Op>(dst, value);
    }
    for (; done < count; ++done) {
        auto dst = data + (Left ? words - done - 1 : done);
        auto src = dst + (Left ? -block : block);
        store<Op>(dst, Left ? (*src << rem) | (src[-1] >> (64 - rem))
                            : (*src >> rem) | (src[1] << (64 - rem)));
    }
    if constexpr (Left) store<Op>(data + block, data[0] << rem);
    else store<Op>(data + count, data[words - 1] >> rem);
    if constexpr (Op == Operation::Assign) {
        auto first = data + (Left ? 0 : words - block);
        for (int i = 0; i < block; ++i) first[i] = 0;
    }
}

template<bool Left, Operation Op>
__attribute__((target("avx512f"))) inline void shift_wide(Word *data, int words, int block, int rem) {
    const auto k = _mm_cvtsi32_si128(rem);
    const auto h = _mm_cvtsi32_si128(64 - rem);
    int count = (words - block - 1) & -8;
    for (int i = 0; i < count; i += 8) {
        auto dst = data + (Left ? words - i - 8 : i);
        auto src = dst + (Left ? -block : block);
        auto main = _mm512_loadu_si512(src);
        auto carry = _mm512_loadu_si512(src + (Left ? -1 : 1));
        auto value = Left ? _mm512_or_si512(_mm512_sll_epi64(main, k), _mm512_srl_epi64(carry, h))
                          : _mm512_or_si512(_mm512_srl_epi64(main, k), _mm512_sll_epi64(carry, h));
        if constexpr (Op == Operation::Or) value = _mm512_or_si512(value, _mm512_loadu_si512(dst));
        if constexpr (Op == Operation::Xor) value = _mm512_xor_si512(value, _mm512_loadu_si512(dst));
        _mm512_storeu_si512(dst, value);
    }
    shift_avx2<Left, Op>(Left ? data : data + count, words - count, block, rem);
}

template<bool Left, Operation Op>
inline void shift(Word *data, int words, int block, int rem) {
    assert(data && 0 <= block && block < words && 0 < rem && rem < 64);
    if (FIRIEXP_SIMD_HAS_AVX512F()) shift_wide<Left, Op>(data, words, block, rem);
    else shift_avx2<Left, Op>(data, words, block, rem);
}
}
#endif

#endif

/**
 * @brief bitsetの共通シフト処理
 */
