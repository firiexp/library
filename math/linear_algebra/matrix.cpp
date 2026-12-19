#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_CPP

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
#include "../internal/fixed_mod_dot_product.cpp"
#undef FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED

template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class H>
constexpr unsigned modulus = 0;

template<class T>
constexpr unsigned modulus<SemiRing<T>> = firiexp_canonical_modulus(static_cast<const T *>(nullptr));

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<unsigned Mod, class Rows>
__attribute__((target("avx2"))) void multiply(
        const Rows &a, const Rows &b, Rows &c, size_t n, size_t p, size_t m) {
    using Dot = FixedModDotProduct<Mod>;
    using Lanes = typename Dot::Lanes;
    using Words = typename Dot::Words;
    constexpr unsigned long long limit = 8ULL * Mod * Mod;
    unsigned local[8 * 256]{};
    vector<unsigned> buffer(p > 256 ? 8 * p : 0);
    unsigned *panel = p > 256 ? buffer.data() : local;
    for (size_t j = 0; j < m; j += 8) {
        size_t cols = m - j < 8 ? m - j : 8;
        for (size_t k = 0; k < p; ++k) {
            for (size_t t = 0; t < cols; ++t) panel[8 * k + t] = b[k][j + t].value();
        }
        for (size_t i = 0; i < n; i += 4) {
            Lanes acc[4][2]{};
            size_t rows = n - i < 4 ? n - i : 4;
            for (size_t first = 0; first < p; first += 8) {
                size_t end = p - first < 8 ? p : first + 8;
                for (size_t k = first; k < end; ++k) {
                    Lanes right = Dot::load(panel + 8 * k);
#pragma GCC unroll 4
                    for (size_t r = 0; r < 4; ++r) {
                        Lanes x = Lanes{} + a[i + (r < rows ? r : 0)][k].value();
                        acc[r][0] += (Lanes)__builtin_ia32_pmuludq256((Words)x, (Words)right);
                        acc[r][1] += (Lanes)__builtin_ia32_pmuludq256((Words)x, (Words)(right >> 32));
                    }
                }
#pragma GCC unroll 4
                for (size_t r = 0; r < 4; ++r) {
                    for (auto &x : acc[r]) x -= (Lanes)(x >= limit) & limit;
                }
            }
            for (size_t r = 0; r < rows; ++r) {
                for (size_t t = 0; t < cols; ++t) c[i + r][j + t].value() = acc[r][t % 2][t / 2] % Mod;
            }
        }
    }
}
#endif
}

template<class T, class Rows>
bool firiexp_matrix_product(const SemiRing<T> *, const Rows &a, const Rows &b, Rows &c,
                            size_t n, size_t p, size_t m) {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    constexpr unsigned mod = matrix_product_detail::modulus<SemiRing<T>>;
    if constexpr (mod > 0 && mod < (1U << 30)) {
        if (__builtin_cpu_supports("avx2")) {
            if (n >= 8 && p >= 8 && m >= 3) {
                matrix_product_detail::multiply<mod>(a, b, c, n, p, m);
                return true;
            }
            using DotProduct = matrix_product_detail::FixedModDotProduct<mod>;
            if (p < 8 && p <= DotProduct::batch && m <= 16) {
                for (size_t i = 0; i < n; ++i) {
                    for (size_t j = 0; j < m; ++j) {
                        unsigned long long sum = 0;
                        for (size_t k = 0; k < p; ++k) sum += 1ULL * a[i][k].value() * b[k][j].value();
                        c[i][j].value() = sum % mod;
                    }
                }
                return true;
            }
            if (n == 1 && m == 1) {
                unsigned long long sum = 0;
                for (size_t first = 0; first < p; first += DotProduct::batch) {
                    size_t end = p - first < DotProduct::batch ? p : first + DotProduct::batch;
                    for (size_t k = first; k < end; ++k) sum += 1ULL * a[0][k].value() * b[k][0].value();
                    sum %= mod;
                }
                c[0][0].value() = sum;
                return true;
            }
        }
    }
#endif
    return false;
}

template<class H>
struct Matrix {
    using T = typename H::T;
    vector<vector<T>> A;
    Matrix() = default;
    Matrix(size_t n, size_t m) : A(n, vector<T>(m, H::zero())) {}
    explicit Matrix(size_t n) : A(n, vector<T>(n, H::zero())) {};
    size_t height() const { return (A.size()); }
    size_t width() const { return (A.empty() ? 0 : A[0].size()); }

    const vector<T> &operator [] (int k) const { return A[k]; }
    vector<T> &operator[] (int k) { return A[k]; }

    static Matrix I(size_t n){
        Matrix mat(n);
        for (size_t i = 0; i < n; ++i) mat[i][i] = H::one();
        return mat;
    }

    Matrix &operator+= (const Matrix &B){
        size_t h = height(), w = width();
        for (size_t i = 0; i < h; ++i) {
            for (size_t j = 0; j < w; ++j) {
                H::add((*this)[i][j], B[i][j]);
            }
        }
        return (*this);
    }

    Matrix &operator-= (const Matrix &B){
        size_t h = height(), w = width();
        for (size_t i = 0; i < h; ++i) {
            for (size_t j = 0; j < w; ++j) {
                H::add((*this)[i][j], -B[i][j]);
            }
        }
        return (*this);
    }

    Matrix &operator*=(const Matrix &B) {
        size_t n = height(), m = B.width(), p = width();
        Matrix C(n, m);
        constexpr unsigned mod = matrix_product_detail::modulus<H>;
        if constexpr (mod != 0) {
            if (firiexp_matrix_product(static_cast<const H *>(nullptr), A, B.A, C.A, n, p, m)) {
                A.swap(C.A);
                return *this;
            }
            if (n >= 8 && p >= 8 && m != 0) {
                vector<unsigned> transposed(p * m), row(p);
                using DotProduct = matrix_product_detail::FixedModDotProduct<mod>;
                DotProduct::transpose_raw(B.A, transposed.data(), p, m, p);
                for (size_t i = 0; i < n; ++i) {
                    for (size_t k = 0; k < p; ++k) row[k] = A[i][k].value();
                    DotProduct::row(
                        row.data(), transposed.data(), p, p, m, C[i].data());
                }
                A.swap(C.A);
                return *this;
            }
        }
        for (size_t i = 0; i < n; ++i) {
            for (size_t k = 0; k < p; ++k) {
                for (size_t j = 0; j < m; ++j) {
                    H::add(C[i][j], H::mul((*this)[i][k], B[k][j]));
                }
            }
        }
        A.swap(C.A);
        return (*this);
    }

    Matrix pow(long long n) const {
        if (n == 0) return I(height());
        Matrix a = *this, res;
        bool started = false;
        while (n > 0) {
            if (n & 1) {
                if (started) res *= a;
                else res = a, started = true;
            }
            n >>= 1;
            if (n) a *= a;
        }
        return res;
    }
    vector<T> pow_apply(long long n, const vector<T> &v) const {
        assert(n >= 0 && height() == width() && v.size() == width());
        if (n == 0) return v;
        auto apply = [](const Matrix &a, const vector<T> &x) {
            vector<T> result(x.size(), H::zero());
            for (size_t i = 0; i < x.size(); ++i) {
                for (size_t j = 0; j < x.size(); ++j) H::add(result[i], H::mul(a[i][j], x[j]));
            }
            return result;
        };
        if (n == 1) return apply(*this, v);
        Matrix a = *this;
        vector<T> result = v;
        while (n > 0) {
            if (n & 1) result = apply(a, result);
            n >>= 1;
            if (n) a *= a;
        }
        return result;
    }
    pair<Matrix, Matrix> pow_sum(long long n) const {
        assert(n >= 0 && height() == width());
        if (n == 0) return {I(height()), Matrix(height())};
        Matrix power = *this, sum = I(height());
        for (int bit = 62 - __builtin_clzll(n); bit >= 0; --bit) {
            sum += power * sum;
            power *= power;
            if ((n >> bit) & 1) {
                sum += power;
                power *= *this;
            }
        }
        return {move(power), move(sum)};
    }
    Matrix operator+(const Matrix &B) const {return Matrix(*this) += B;}
    Matrix operator-(const Matrix &B) const {return Matrix(*this) -= B;}
    Matrix operator*(const Matrix &B) const {
        Matrix result = *this;
        result *= B;
        return result;
    }
};

template<class H>
using matrix = Matrix<H>;

#endif

/**
 * @brief 動的サイズの行列(Matrix)
 */
