#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_MATRIX_PRODUCT_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_MATRIX_PRODUCT_CPP

#include "../../util/internal/simd.cpp"

template<int Id> class dynamic_modint;

template<class Value>
struct SemiRing {
    using T = Value;
    static T mul(T x, T y) {
        if constexpr (is_same_v<T, bool>) return x && y;
        else return x * y;
    }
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
                if constexpr (W == 16) ModularMatrixBlock<Mod>::block16(x, panel.data(), z, rows, cols, p, mod);
                else ModularMatrixBlock<Mod>::block8(x, panel.data(), z, rows, cols, p, mod);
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

template<class H>
inline constexpr bool modular = modulus<H> || dynamic<H>;

template<class H, class Rows>
inline void multiply(const Rows &a, const Rows &b, Rows &c, size_t n, size_t p, size_t m) {
    using T = typename H::T;
    if constexpr (modulus<H> != 1)
        ModularMatrixProduct<modulus<H>>::template multiply<T>(a, b, c, n, p, m, T::get_mod());
}
}

#endif

/**
 * @brief 半環と mod 付き行列積
 */
