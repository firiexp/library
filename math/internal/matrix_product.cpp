#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_MATRIX_PRODUCT_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_MATRIX_PRODUCT_CPP

#include "../../util/internal/simd.cpp"

template<int Id> class dynamic_modint;

template<class Value>
struct SemiRing {
    using T = Value;
    static T mul(T x, T y) { return x * y; }
    static void add(T &x, T y) { x += y; }
    static T one() { return T(1); }
    static T zero() { return T(0); }
};

namespace matrix_product_detail {
#define FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED
#include "fixed_mod_dot_product.cpp"
#undef FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED

template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class H>
inline constexpr unsigned modulus = 0;

template<class T>
inline constexpr unsigned modulus<SemiRing<T>> = firiexp_canonical_modulus(static_cast<const T *>(nullptr));

template<class H>
inline constexpr bool dynamic = false;

template<int Id>
inline constexpr bool dynamic<SemiRing<dynamic_modint<Id>>> = true;

template<class H, bool Subtract = false>
inline void accumulate(typename H::T &x, const typename H::T &y) {
    if constexpr (dynamic<H> || modulus<H> > (1u << 31)) {
        unsigned m = H::T::get_mod();
        unsigned long long z = x.value();
        z += Subtract ? m - y.value() : y.value();
        x.value() = unsigned(z >= m ? z - m : z);
    } else if constexpr (Subtract) H::add(x, -y);
    else H::add(x, y);
}

template<unsigned Mod>
struct ModularMatrixProduct {
    using U64 = unsigned long long;

#if FIRIEXP_HAS_X86_SIMD
    template<class V, size_t R, size_t... I>
    [[gnu::always_inline]] static void reduce(V (&v)[R][2], U64 sub, index_sequence<I...>) {
        ((v[I / 2][I % 2] = v[I / 2][I % 2] >= (1ULL << 63)
            ? v[I / 2][I % 2] - sub : v[I / 2][I % 2]), ...);
    }

    template<class T, class V, size_t R>
    [[gnu::always_inline]] static void write(T *const *c, V (&acc)[R][2], size_t rows, size_t cols, unsigned m) {
        if (cols == 2 * R) {
            for (size_t r = 0; r < rows; ++r) {
#pragma GCC unroll 8
                for (size_t j = 0; j < R; ++j) {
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

    template<class T>
    __attribute__((target("avx512f")))
    static void block16(const T *const *a, const unsigned *panel, T *const *c, size_t rows,
                        size_t cols, size_t p, unsigned m) {
        if constexpr (Mod) m = Mod;
        size_t batch = (1ULL << 63) / (U64(m) * m);
        U64 sub = U64(m) * m * batch;
        Wide acc[8][2]{};
        size_t k = 0;
        while (k < p) {
            size_t end = p - k < batch ? p : k + batch;
            for (; k < end; ++k) {
                Wide y;
                __builtin_memcpy(&y, panel + 16 * k, 64);
#pragma GCC unroll 8
                for (int r = 0; r < 8; ++r) {
                    Words x = Words{} + int(a[r][k].value());
                    acc[r][0] += mul(x, (Words)y);
                    acc[r][1] += mul(x, (Words)(y >> 32));
                }
            }
            if (k == p) break;
            reduce(acc, sub, make_index_sequence<16>{});
        }
        write(c, acc, rows, cols, m);
    }

    template<class T>
    __attribute__((target("avx2")))
    static void block8(const T *const *a, const unsigned *panel, T *const *c, size_t rows,
                       size_t cols, size_t p, unsigned m) {
        using Vec = U64 __attribute__((vector_size(32)));
        using Ints = int __attribute__((vector_size(32)));
        if constexpr (Mod) m = Mod;
        size_t batch = (1ULL << 63) / (U64(m) * m);
        U64 sub = U64(m) * m * batch;
        Vec acc[4][2]{};
        size_t k = 0;
        while (k < p) {
            size_t end = p - k < batch ? p : k + batch;
            for (; k < end; ++k) {
                Vec y;
                __builtin_memcpy(&y, panel + 8 * k, 32);
#pragma GCC unroll 4
                for (int r = 0; r < 4; ++r) {
                    Ints x = Ints{} + int(a[r][k].value());
                    acc[r][0] += (Vec)__builtin_ia32_pmuludq256(x, (Ints)y);
                    acc[r][1] += (Vec)__builtin_ia32_pmuludq256(x, (Ints)(y >> 32));
                }
            }
            if (k == p) break;
            reduce(acc, sub, make_index_sequence<8>{});
        }
        write(c, acc, rows, cols, m);
    }

    template<size_t W, class T, class Rows>
    static void packed(const Rows &a, const Rows &b, Rows &c, size_t n, size_t p, size_t m, unsigned mod) {
        constexpr size_t R = W / 2;
        vector<unsigned> panel(W * p);
        for (size_t j = 0; j < m; j += W) {
            size_t cols = m - j < W ? m - j : W;
            for (size_t k = 0; k < p; ++k)
                for (size_t t = 0; t < cols; ++t) panel[W * k + t] = b[k][j + t].value();
            for (size_t i = 0; i < n; i += R) {
                size_t rows = n - i < R ? n - i : R;
                const T *x[R];
                T *z[R];
                for (size_t r = 0; r < R; ++r) {
                    size_t row = i + (r < rows ? r : 0);
                    x[r] = &a[row][0];
                    z[r] = &c[row][j];
                }
                if constexpr (W == 16) block16(x, panel.data(), z, rows, cols, p, mod);
                else block8(x, panel.data(), z, rows, cols, p, mod);
            }
        }
    }
#endif

    template<class Rows>
    static void scalar(const Rows &a, const Rows &b, Rows &c, size_t n, size_t p, size_t m, unsigned mod) {
        if constexpr (Mod) mod = Mod;
        U64 batch = (~U64(0) - (mod - 1)) / (U64(mod - 1) * (mod - 1));
        if (p == 1) {
            for (size_t i = 0; i < n; ++i) {
                U64 x = a[i][0].value();
                for (size_t j = 0; j < m; ++j) c[i][j].value() = x * b[0][j].value() % mod;
            }
            return;
        }
        if (Mod <= (1u << 30) && p >= 8 && n >= 8 && m >= 3) {
            vector<unsigned> right(2 * p);
            for (size_t j = 0; j < m; j += 2) {
                for (size_t k = 0; k < p; ++k) {
                    right[2 * k] = b[k][j].value();
                    right[2 * k + 1] = j + 1 < m ? b[k][j + 1].value() : 0;
                }
                for (size_t i = 0; i < n; i += 2) {
                    const auto *x = &a[i][0];
                    const auto *y = i + 1 < n ? &a[i + 1][0] : x;
                    U64 s = 0, t = 0, u = 0, v = 0;
                    for (size_t k = 0; k < p;) {
                        size_t end = p - k < batch ? p : k + batch;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 4
#endif
                        for (; k < end; ++k) {
                            U64 a0 = x[k].value(), a1 = y[k].value();
                            U64 b0 = right[2 * k], b1 = right[2 * k + 1];
                            s += a0 * b0;
                            t += a0 * b1;
                            u += a1 * b0;
                            v += a1 * b1;
                        }
                        s %= mod;
                        t %= mod;
                        u %= mod;
                        v %= mod;
                    }
                    c[i][j].value() = unsigned(s);
                    if (j + 1 < m) c[i][j + 1].value() = unsigned(t);
                    if (i + 1 < n) {
                        c[i + 1][j].value() = unsigned(u);
                        if (j + 1 < m) c[i + 1][j + 1].value() = unsigned(v);
                    }
                }
            }
            return;
        }
        if constexpr (Mod) {
            if (p >= 8 && n >= 8) {
                using Dot = FixedModDotProduct<Mod>;
                constexpr size_t tile = 32;
                vector<unsigned> trans(p * (m < tile ? m : tile)), row(p);
                for (size_t j = 0; j < m; j += tile) {
                    size_t cols = m - j < tile ? m - j : tile;
                    for (size_t k = 0; k < p; ++k)
                        for (size_t t = 0; t < cols; ++t) trans[t * p + k] = b[k][j + t].value();
                    for (size_t i = 0; i < n; ++i) {
                        for (size_t k = 0; k < p; ++k) row[k] = a[i][k].value();
                        Dot::row(row.data(), trans.data(), p, p, cols, &c[i][j]);
                    }
                }
                return;
            }
        }
        if (m >= 24) {
            vector<U64> sums(m);
            for (size_t i = 0; i < n; ++i) {
                fill(sums.begin(), sums.end(), 0);
                for (size_t k = 0; k < p;) {
                    size_t end = p - k < batch ? p : k + batch;
                    for (; k < end; ++k) {
                        U64 x = a[i][k].value();
                        for (size_t j = 0; j < m; ++j) sums[j] += x * b[k][j].value();
                    }
                    for (U64 &x : sums) x %= mod;
                }
                for (size_t j = 0; j < m; ++j) c[i][j].value() = unsigned(sums[j]);
            }
            return;
        }
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < m; ++j) {
                U64 sum = 0;
                for (size_t k = 0; k < p;) {
                    size_t end = p - k < batch ? p : k + batch;
                    for (; k < end; ++k) sum += U64(a[i][k].value()) * b[k][j].value();
                    sum %= mod;
                }
                c[i][j].value() = unsigned(sum);
            }
        }
    }

    template<class T, class Rows>
    static void multiply(const Rows &a, const Rows &b, Rows &c, size_t n, size_t p, size_t m, unsigned mod) {
        if constexpr (Mod) mod = Mod;
        assert(mod);
        if (!n || !p || !m || mod == 1) return;
#if FIRIEXP_HAS_X86_SIMD
        if (mod <= (1u << 31) && n >= 8 && p >= 8 && m >= 9 && FIRIEXP_SIMD_HAS_AVX512F())
            return packed<16, T>(a, b, c, n, p, m, mod);
        if (mod <= (1u << 31) && n >= 4 && p >= 8 && m >= 3 && FIRIEXP_SIMD_HAS_AVX2())
            return packed<8, T>(a, b, c, n, p, m, mod);
#endif
        scalar(a, b, c, n, p, m, mod);
    }
};
}

template<class T, class Rows>
inline bool firiexp_matrix_product(const SemiRing<T> *, const Rows &a, const Rows &b, Rows &c,
                                   size_t n, size_t p, size_t m) {
    using H = SemiRing<T>;
    constexpr unsigned mod = matrix_product_detail::modulus<H>;
    if constexpr (mod || matrix_product_detail::dynamic<H>) {
        if constexpr (mod != 1) {
            matrix_product_detail::ModularMatrixProduct<mod>::template multiply<T>(
                a, b, c, n, p, m, T::get_mod());
        }
        return true;
    }
    return false;
}

#endif

/**
 * @brief 半環と mod 付き行列積
 */
