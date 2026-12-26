#include "../../util/internal/simd.cpp"

#if !defined(FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_CPP) || defined(FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED)
#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED
#define FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_CPP
#endif

template<unsigned Mod>
struct FixedModDotProduct {
    using Wide = unsigned long long;
    static constexpr Wide max_term = 1ULL * (Mod - 1) * (Mod - 1);
    static constexpr Wide safe_terms = Mod == 1 ? 64 : (~0ULL - (Mod - 1)) / max_term;
    static constexpr size_t batch = safe_terms < 64 ? safe_terms : 64;

    template<bool Pair>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    static pair<unsigned, unsigned> scalar(const unsigned *a, const unsigned *b, size_t stride, size_t n) {
        Wide first = 0, second = 0;
        size_t k = 0;
        for (; n - k >= batch; k += batch) {
            Wide acc0 = 0, acc1 = 0;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 64
#endif
            for (size_t t = 0; t < batch; ++t) {
                acc0 += Wide(a[k + t]) * b[k + t];
                if constexpr (Pair) acc1 += Wide(a[k + t]) * b[stride + k + t];
            }
            first += acc0 % Mod;
            if (first >= Mod) first -= Mod;
            if constexpr (Pair) {
                second += acc1 % Mod;
                if (second >= Mod) second -= Mod;
            }
        }
        for (; k < n; ++k) {
            first += Wide(a[k]) * b[k];
            if constexpr (Pair) second += Wide(a[k]) * b[stride + k];
        }
        return {first % Mod, second % Mod};
    }

#if FIRIEXP_HAS_X86_SIMD
    using Lanes = Wide __attribute__((vector_size(32)));
    using Words = int __attribute__((vector_size(32)));

    __attribute__((target("avx2"))) static Lanes load(const unsigned *p) {
        Lanes v;
        __builtin_memcpy(&v, p, sizeof(v));
        return v;
    }
    __attribute__((target("avx2"))) static Lanes products(Lanes a, Lanes b) {
        return (Lanes)__builtin_ia32_pmuludq256((Words)a, (Words)b)
             + (Lanes)__builtin_ia32_pmuludq256((Words)(a >> 32), (Words)(b >> 32));
    }

    template<bool Pair>
    __attribute__((target("avx2"))) static pair<unsigned, unsigned> avx2(
            const unsigned *a, const unsigned *b, size_t stride, size_t n) {
        Wide first = 0, second = 0;
        size_t k = 0;
        for (; n - k >= batch; k += batch) {
            Lanes acc0{}, acc1{};
            size_t t = 0;
            for (; t + 8 <= batch; t += 8) {
                Lanes left = load(a + k + t);
                acc0 += products(left, load(b + k + t));
                if constexpr (Pair) acc1 += products(left, load(b + stride + k + t));
            }
            first += acc0[0] + acc0[1] + acc0[2] + acc0[3];
            if constexpr (Pair) second += acc1[0] + acc1[1] + acc1[2] + acc1[3];
            for (; t < batch; ++t) {
                first += Wide(a[k + t]) * b[k + t];
                if constexpr (Pair) second += Wide(a[k + t]) * b[stride + k + t];
            }
            first %= Mod;
            if constexpr (Pair) second %= Mod;
        }
        for (; k < n; ++k) {
            first += Wide(a[k]) * b[k];
            if constexpr (Pair) second += Wide(a[k]) * b[stride + k];
        }
        return {first % Mod, second % Mod};
    }
#endif

    template<class T>
    static void row(const unsigned *a, const unsigned *b, size_t stride, size_t n, size_t cols, T *out) {
        auto write = [&](auto single, auto paired) {
            size_t j = 0;
            for (; j + 1 < cols; j += 2) {
                auto values = paired(a, b + j * stride, stride, n);
                out[j].value() = values.first;
                out[j + 1].value() = values.second;
            }
            if (j < cols) out[j].value() = single(a, b + j * stride, stride, n).first;
        };
#if FIRIEXP_HAS_X86_SIMD
        if (batch >= 8 && FIRIEXP_SIMD_HAS_AVX2()) {
            write(avx2<false>, avx2<true>);
            return;
        }
#endif
        write(scalar<false>, scalar<true>);
    }

    template<class Rows>
    static void transpose_raw(const Rows &rows, unsigned *dst, size_t n, size_t m, size_t stride) {
        size_t tile = m >= 256 ? 16 : m;
        for (size_t first = 0; first < m; first += tile) {
            size_t end = m - first < tile ? m : first + tile;
            for (size_t i = 0; i < n; ++i) {
                for (size_t j = first; j < end; ++j) dst[j * stride + i] = rows[i][j].value();
            }
        }
    }
};

#if FIRIEXP_HAS_X86_SIMD
template<unsigned Mod>
struct ModularMatrixBlock {
    using U64 = unsigned long long;

    template<class V, size_t R, size_t... I>
    [[gnu::always_inline]] static void reduce(V (&v)[R][2], U64 sub, index_sequence<I...>) {
        ((v[I / 2][I % 2] = v[I / 2][I % 2] >= (1ULL << 63)
            ? v[I / 2][I % 2] - sub : v[I / 2][I % 2]), ...);
    }

    template<class T, class V, size_t R>
    [[gnu::always_inline]] static void write(T *const *c, V (&acc)[R][2], size_t rows, size_t cols, unsigned m) {
        constexpr size_t lanes = sizeof(V) / sizeof(U64);
        if (cols == 2 * lanes) {
            for (size_t r = 0; r < rows; ++r) {
#pragma GCC unroll 8
                for (size_t j = 0; j < lanes; ++j) {
                    c[r][2 * j].value() = acc[r][0][j] % m;
                    c[r][2 * j + 1].value() = acc[r][1][j] % m;
                }
            }
        } else {
            for (size_t r = 0; r < rows; ++r)
                for (size_t j = 0; j < cols; ++j) c[r][j].value() = acc[r][j % 2][j / 2] % m;
        }
    }

    using Wide = U64 __attribute__((vector_size(64)));
    using Words = int __attribute__((vector_size(64)));

    __attribute__((target("avx512f")))
    static Wide mul(Words x, Words y) {
#if defined(__clang__)
        return (Wide)__builtin_ia32_pmuludq512(x, y);
#else
        using Signed = long long __attribute__((vector_size(64)));
        return (Wide)__builtin_ia32_pmuludq512_mask(x, y, Signed{}, (unsigned char)-1);
#endif
    }

    template<size_t R = 8, class T>
    __attribute__((target("avx512f")))
    static void block16(const T *const *a, const unsigned *panel, T *const *c, size_t rows,
                        size_t cols, size_t p, unsigned m) {
        if constexpr (Mod) m = Mod;
        size_t batch = (1ULL << 63) / (U64(m) * m);
        U64 sub = U64(m) * m * batch;
        Wide acc[R][2]{};
        size_t k = 0;
        while (k < p) {
            size_t end = p - k < batch ? p : k + batch;
            for (; k < end; ++k) {
                Wide y;
                __builtin_memcpy(&y, panel + 16 * k, 64);
#pragma GCC unroll 8
                for (size_t r = 0; r < R; ++r) {
                    Words x = Words{} + int(a[r][k].value());
                    acc[r][0] += mul(x, (Words)y);
                    acc[r][1] += mul(x, (Words)(y >> 32));
                }
            }
            if (k == p) break;
            reduce(acc, sub, make_index_sequence<2 * R>{});
        }
        write(c, acc, rows, cols, m);
    }

    template<size_t R = 4, class T>
    __attribute__((target("avx2")))
    static void block8(const T *const *a, const unsigned *panel, T *const *c, size_t rows,
                       size_t cols, size_t p, unsigned m) {
        using Vec = U64 __attribute__((vector_size(32)));
        using Ints = int __attribute__((vector_size(32)));
        if constexpr (Mod) m = Mod;
        size_t batch = (1ULL << 63) / (U64(m) * m);
        U64 sub = U64(m) * m * batch;
        Vec acc[R][2]{};
        size_t k = 0;
        while (k < p) {
            size_t end = p - k < batch ? p : k + batch;
            for (; k < end; ++k) {
                Vec y;
                __builtin_memcpy(&y, panel + 8 * k, 32);
#pragma GCC unroll 4
                for (size_t r = 0; r < R; ++r) {
                    Ints x = Ints{} + int(a[r][k].value());
                    acc[r][0] += (Vec)__builtin_ia32_pmuludq256(x, (Ints)y);
                    acc[r][1] += (Vec)__builtin_ia32_pmuludq256(x, (Ints)(y >> 32));
                }
            }
            if (k == p) break;
            reduce(acc, sub, make_index_sequence<2 * R>{});
        }
        write(c, acc, rows, cols, m);
    }
};
#endif

#endif

/**
 * @brief mod を指定した内積
 */
