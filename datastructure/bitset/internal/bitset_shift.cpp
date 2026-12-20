#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_INTERNAL_BITSET_SHIFT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_INTERNAL_BITSET_SHIFT_CPP

#include "../../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>

namespace bitset_shift_detail {
using Word = unsigned long long;
constexpr int threshold_words = 128;
enum class Operation { Assign, Or, Xor };

template<Operation Op, class T>
__attribute__((target("avx2"))) inline void store(T *dst, T value) {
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
__attribute__((target("avx2"))) inline void shift(Word *data, int words, int block, int rem) {
    const auto main_shift = _mm_cvtsi32_si128(rem);
    const auto carry_shift = _mm_cvtsi32_si128(64 - rem);
    if constexpr (Left) {
        int i = words;
        for (; i - block > 4; i -= 4) {
            auto src = data + (i - 4 - block);
            auto main = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src));
            auto carry = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src - 1));
            store_vector<Op>(data + i - 4, _mm256_or_si256(
                _mm256_sll_epi64(main, main_shift), _mm256_srl_epi64(carry, carry_shift)));
        }
        for (--i; i > block; --i) {
            store<Op>(data + i, (data[i - block] << rem) | (data[i - block - 1] >> (64 - rem)));
        }
        store<Op>(data + block, data[0] << rem);
        if constexpr (Op == Operation::Assign) for (int j = 0; j < block; ++j) data[j] = 0;
    } else {
        int i = 0;
        int last = words - block - 1;
        for (; last - i >= 4; i += 4) {
            auto src = data + i + block;
            auto main = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src));
            auto carry = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src + 1));
            store_vector<Op>(data + i, _mm256_or_si256(
                _mm256_srl_epi64(main, main_shift), _mm256_sll_epi64(carry, carry_shift)));
        }
        for (; i < last; ++i) {
            store<Op>(data + i, (data[i + block] >> rem) | (data[i + block + 1] << (64 - rem)));
        }
        store<Op>(data + last, data[words - 1] >> rem);
        if constexpr (Op == Operation::Assign) for (int j = last + 1; j < words; ++j) data[j] = 0;
    }
}
}
#endif

#endif

/**
 * @brief bitsetの共通シフト処理
 */
