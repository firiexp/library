#ifndef FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_XOR_BASIS_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace xor_basis_detail {
template<class T>
struct Unsigned : make_unsigned<T> {};
#if defined(__SIZEOF_INT128__)
template<> struct Unsigned<__int128_t> { using type = __uint128_t; };
template<> struct Unsigned<__uint128_t> { using type = __uint128_t; };
#endif
}

template<class T>
struct XorBasis {
    static_assert(numeric_limits<T>::is_bounded && numeric_limits<T>::is_integer &&
                  !is_same_v<remove_cv_t<T>, bool>);

    using U = typename xor_basis_detail::Unsigned<remove_cv_t<T>>::type;
    static constexpr int B = numeric_limits<U>::digits;

    std::array<U, B> basis{};
    int rank = 0;
    U pivots = 0;

    int size() const { return rank; }
    bool empty() const { return rank == 0; }

    bool add(T x) {
        if (rank == B) return false;
        U y = reduce_scalar(static_cast<U>(x));
        if (!y) return false;
        int p = highest(y);
        U bit = U(1) << p;
        if (pivots > bit) {
#if FIRIEXP_HAS_X86_SIMD
            if constexpr (B == 32 || B == 64) {
                if (FIRIEXP_SIMD_HAS_AVX2()) {
                    clear_pivot(p, bit, y);
                    pivots |= bit;
                    ++rank;
                    return true;
                }
            }
#endif
            for (int i = p + 1; i < B; ++i)
                basis[i] ^= (U(0) - ((basis[i] >> p) & 1)) & y;
        }
        basis[p] = y;
        pivots |= bit;
        ++rank;
        return true;
    }

    bool contains(T x) const {
        return reduce_unsigned(static_cast<U>(x)) == 0;
    }

    T get_min(T x = 0) const {
        return static_cast<T>(reduce_unsigned(static_cast<U>(x)));
    }

    T get_max(T x = 0) const {
        U y = ~static_cast<U>(x);
        return static_cast<T>(U(~reduce_unsigned(y)));
    }

    optional<T> kth(U k) const {
        if (rank < B && k >= (U(1) << rank)) return nullopt;
        if (rank == B) return static_cast<T>(k);
        if (!k) return T(0);
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (B <= 64) {
            if (FIRIEXP_SIMD_HAS_BMI2()) {
                U value = 0;
                for (U mask = deposit(k, pivots); mask; mask &= mask - 1) value ^= basis[lowest(mask)];
                return static_cast<T>(value);
            }
        }
#endif
        U value = 0;
        for (U mask = pivots; k; mask &= mask - 1, k >>= 1)
            value ^= (U(0) - (k & 1)) & basis[lowest(mask)];
        return static_cast<T>(value);
    }

    U order_of_key(T x) const {
        if (rank == B) return static_cast<U>(x);
        U target = static_cast<U>(x);
        U diff = reduce_unsigned(target);
        if (!diff) return pack(target);
        U bit = U(1) << highest(diff);
        if (target & bit) return pack(target | (bit - 1)) + 1;
        return pack(target & -bit);
    }

    void merge(const XorBasis& other) {
        for (U mask = other.pivots; mask && rank < B; mask &= mask - 1) {
            add(static_cast<T>(other.basis[lowest(mask)]));
        }
    }

    XorBasis intersection(const XorBasis& other) const {
        if (!(pivots & other.pivots)) return {};
        if (rank == B) return other;
        if (other.rank == B) return *this;
        XorBasis result;
        std::array<U, B> row = basis, source{};
        for (U mask = other.pivots & ~pivots; mask; mask &= mask - 1) {
            int p = lowest(mask);
            row[p] = source[p] = other.basis[p];
        }
        for (U mask = pivots & other.pivots; mask; mask &= mask - 1) {
            int p = lowest(mask);
            U y = other.basis[p], x = y ^ basis[p];
            while (x) {
                int j = highest(x);
                if (row[j]) {
                    x ^= row[j];
                    y ^= source[j];
                } else {
                    row[j] = x;
                    source[j] = y;
                    break;
                }
            }
            if (!x) {
                result.basis[p] = y;
                result.pivots |= U(1) << p;
                ++result.rank;
            }
        }
        return result;
    }

private:
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    __attribute__((target("avx2")))
    void clear_pivot(int p, U bit, U y) {
        constexpr int lanes = 32 / sizeof(U);
        int start = (p + 1) / lanes * lanes;
        if constexpr (B == 32) {
            __m256i vbit = _mm256_set1_epi32(int(bit));
            __m256i vy = _mm256_set1_epi32(int(y));
            for (int i = start; i < B; i += lanes) {
                __m256i x = _mm256_loadu_si256((const __m256i*)(basis.data() + i));
                __m256i m = _mm256_cmpeq_epi32(_mm256_and_si256(x, vbit), vbit);
                x = _mm256_xor_si256(x, _mm256_and_si256(m, vy));
                _mm256_storeu_si256((__m256i*)(basis.data() + i), x);
            }
        } else if constexpr (B == 64) {
            __m256i vbit = _mm256_set1_epi64x(static_cast<long long>(bit));
            __m256i vy = _mm256_set1_epi64x(static_cast<long long>(y));
            for (int i = start; i < B; i += lanes) {
                __m256i x = _mm256_loadu_si256((const __m256i*)(basis.data() + i));
                __m256i m = _mm256_cmpeq_epi64(_mm256_and_si256(x, vbit), vbit);
                x = _mm256_xor_si256(x, _mm256_and_si256(m, vy));
                _mm256_storeu_si256((__m256i*)(basis.data() + i), x);
            }
        }
        basis[p] = y;
    }

    __attribute__((target("bmi2")))
    static U deposit(U k, U mask) { return _pdep_u64(k, mask); }

    __attribute__((target("bmi2")))
    static U extract(U x, U mask) { return _pext_u64(x, mask); }
#endif

    static int highest(U x) {
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (B > 64) {
            if (x >> 64) return 127 - __builtin_clzll(x >> 64);
        }
        return 63 - __builtin_clzll(x);
#else
        int i = 0;
        while ((x >>= 1) != 0) ++i;
        return i;
#endif
    }

    static int lowest(U x) {
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (B > 64) {
            if (!static_cast<unsigned long long>(x)) return 64 + __builtin_ctzll(x >> 64);
        }
        return __builtin_ctzll(x);
#else
        return highest(U(x & -x));
#endif
    }

    U pack(U x) const {
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (B <= 64) {
            if (FIRIEXP_SIMD_HAS_BMI2()) return extract(x, pivots);
        }
#endif
        U value = 0;
        for (U mask = pivots, bit = 1; mask; mask &= mask - 1, bit <<= 1)
            value |= (x & (mask & -mask)) ? bit : 0;
        return value;
    }

    U reduce_scalar(U x) const {
        for (U mask = x & pivots; mask; mask &= mask - 1) x ^= basis[lowest(mask)];
        return x;
    }

    U reduce_unsigned(U x) const {
        if (rank == B) return 0;
        return reduce_scalar(x);
    }
};

#endif

/**
 * @brief XOR基底(Linear Basis)
 */
