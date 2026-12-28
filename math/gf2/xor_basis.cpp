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
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (B == 32 || B == 64) {
            if (FIRIEXP_SIMD_HAS_AVX512F()) return add_vector(static_cast<U>(x));
        }
#endif
        U y = reduce_scalar(static_cast<U>(x));
        if (!y) return false;
        int p = highest(y);
        U bit = U(1) << p;
        if (pivots > bit) {
            constexpr int step = B % 8 ? 1 : 8;
            for (int i = (p + 1) / step * step; i < B; i += step)
                for (int j = i; j < i + step; ++j)
                    basis[j] ^= (U(0) - ((basis[j] >> p) & 1)) & y;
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
        if constexpr (B == 32 || B == 64) {
            if (FIRIEXP_SIMD_HAS_BMI2() && FIRIEXP_SIMD_HAS_AVX512F())
                return static_cast<T>(select(deposit(k, pivots)));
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
    __attribute__((target("avx512f")))
    bool add_vector(U x) {
        U y = (x & pivots) ? x ^ select(x) : x;
        if (!y) return false;
        int p = highest(y);
        U bit = U(1) << p;
        if (pivots < bit) basis[p] = y;
        else clear_pivot(bit, y);
        pivots |= bit;
        ++rank;
        return true;
    }

    __attribute__((target("avx512f")))
    void clear_pivot(U bit, U y) {
        constexpr int lanes = 64 / sizeof(U);
        for (int i = 0; i < B; i += lanes) {
            auto x = _mm512_loadu_si512(basis.data() + i);
            if constexpr (B == 32) {
                auto m = _mm512_test_epi32_mask(x, _mm512_set1_epi32(bit)) | (bit >> i);
                x = _mm512_mask_xor_epi32(x, m, x, _mm512_set1_epi32(y));
            } else if constexpr (B == 64) {
                auto m = _mm512_test_epi64_mask(x, _mm512_set1_epi64(bit)) | (bit >> i);
                x = _mm512_mask_xor_epi64(x, m, x, _mm512_set1_epi64(y));
            }
            _mm512_storeu_si512(basis.data() + i, x);
        }
    }

    __attribute__((target("avx512f")))
    U select(U mask) const {
        constexpr int lanes = 64 / sizeof(U);
        __m512i a = _mm512_setzero_si512(), b = a;
        if constexpr (B == 32) {
            a = _mm512_maskz_loadu_epi32(mask, basis.data());
            b = _mm512_maskz_loadu_epi32(mask >> 16, basis.data() + 16);
        } else if constexpr (B == 64) {
            for (int i = 0; i < 64; i += 16) {
                a = _mm512_xor_si512(a, _mm512_maskz_loadu_epi64(mask >> i, basis.data() + i));
                b = _mm512_xor_si512(b, _mm512_maskz_loadu_epi64(mask >> (i + 8), basis.data() + i + 8));
            }
        }
        alignas(64) U parts[lanes];
        _mm512_store_si512(parts, _mm512_xor_si512(a, b));
        U result = 0;
        for (U x : parts) result ^= x;
        return result;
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
        if (!(x & pivots)) return x;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (B == 32 || B == 64) {
            if (FIRIEXP_SIMD_HAS_AVX512F()) return x ^ select(x);
        }
#endif
        return reduce_scalar(x);
    }
};

#endif

/**
 * @brief XOR基底(Linear Basis)
 */
