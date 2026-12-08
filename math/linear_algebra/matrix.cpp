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
}

template<class H>
struct matrix {
    using T = typename H::T;
    vector<vector<T>> A;
    matrix() = default;
    matrix(size_t n, size_t m) : A(n, vector<T>(m, H::zero())) {}
    explicit matrix(size_t n) : A(n, vector<T>(n, H::zero())) {};
    size_t height() const { return (A.size()); }
    size_t width() const { return (A.empty() ? 0 : A[0].size()); }

    const vector<T> &operator [] (int k) const { return A[k]; }
    vector<T> &operator[] (int k) { return A[k]; }

    static matrix I(size_t n){
        matrix mat(n);
        for (size_t i = 0; i < n; ++i) mat[i][i] = H::one();
        return mat;
    }

    matrix &operator+= (const matrix &B){
        size_t h = height(), w = width();
        for (size_t i = 0; i < h; ++i) {
            for (size_t j = 0; j < w; ++j) {
                H::add((*this)[i][j], B[i][j]);
            }
        }
        return (*this);
    }

    matrix &operator-= (const matrix &B){
        size_t h = height(), w = width();
        for (size_t i = 0; i < h; ++i) {
            for (size_t j = 0; j < w; ++j) {
                H::add((*this)[i][j], -B[i][j]);
            }
        }
        return (*this);
    }

    matrix &operator*=(const matrix &B) {
        size_t n = height(), m = B.width(), p = width();
        matrix C(n, m);
        constexpr unsigned mod = matrix_product_detail::modulus<H>;
        if constexpr (mod != 0) {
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

    matrix pow(long long n) const {
        if (n == 0) return I(height());
        matrix a = *this, res;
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
        auto apply = [](const matrix &a, const vector<T> &x) {
            vector<T> result(x.size(), H::zero());
            for (size_t i = 0; i < x.size(); ++i) {
                for (size_t j = 0; j < x.size(); ++j) H::add(result[i], H::mul(a[i][j], x[j]));
            }
            return result;
        };
        if (n == 1) return apply(*this, v);
        matrix a = *this;
        vector<T> result = v;
        while (n > 0) {
            if (n & 1) result = apply(a, result);
            n >>= 1;
            if (n) a *= a;
        }
        return result;
    }
    pair<matrix, matrix> pow_sum(long long n) const {
        assert(n >= 0 && height() == width());
        if (n == 0) return {I(height()), matrix(height())};
        matrix power = *this, sum = I(height());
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
    matrix operator+(const matrix &B) const {return matrix(*this) += B;}
    matrix operator-(const matrix &B) const {return matrix(*this) -= B;}
    matrix operator*(const matrix &B) const {
        matrix result = *this;
        result *= B;
        return result;
    }
};

/**
 * @brief 行列(Matrix)
 */
