#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_CPP

#include "../internal/matrix_product.cpp"

template<class H>
struct Matrix {
    using T = typename H::T;
private:
    vector<T> data;
    size_t h = 0, w = 0;

    template<class Iter>
    struct Row {
        Iter first;
        const size_t count;

        decltype(auto) operator[](size_t j) const { assert(j < count); return first[j]; }
        Iter begin() const { return first; }
        Iter end() const { return first + count; }
        size_t size() const { return count; }
    };

    template<bool Subtract = false>
    static void add(typename vector<T>::reference x, T y) {
        if constexpr (is_same_v<T, bool>) {
            bool z = x;
            matrix_product_detail::accumulate<H, Subtract>(z, y);
            x = z;
        } else matrix_product_detail::accumulate<H, Subtract>(x, y);
    }

public:
    Matrix() = default;
    Matrix(size_t n, size_t m) : h(n), w(m) {
        assert(!m || n <= data.max_size() / m);
        if constexpr (matrix_product_detail::dynamic<H>) assert(T::get_mod());
        data = vector<T>(n * m, H::zero());
    }
    explicit Matrix(size_t n) : Matrix(n, n) {}
    size_t height() const { return h; }
    size_t width() const { return w; }

    auto operator[](size_t i) const {
        assert(i < h);
        return Row<typename vector<T>::const_iterator>{data.begin() + i * w, w};
    }
    auto operator[](size_t i) {
        assert(i < h);
        return Row<typename vector<T>::iterator>{data.begin() + i * w, w};
    }
    auto begin() const { return data.begin(); }
    auto end() const { return data.end(); }
    auto begin() { return data.begin(); }
    auto end() { return data.end(); }

    vector<vector<T>> to_vector() const {
        vector<vector<T>> rows;
        rows.reserve(h);
        for (size_t i = 0; i < h; ++i) {
            auto row = (*this)[i];
            rows.emplace_back(row.begin(), row.end());
        }
        return rows;
    }
    friend bool operator==(const Matrix &a, const Matrix &b) {
        return a.h == b.h && a.w == b.w && a.data == b.data;
    }

    static Matrix I(size_t n) {
        Matrix a(n);
        for (size_t i = 0; i < n; ++i) a[i][i] = H::one();
        return a;
    }

    Matrix &operator+=(const Matrix &b) {
        assert(h == b.h && w == b.w);
        for (size_t i = 0; i < data.size(); ++i) add(data[i], b.data[i]);
        return *this;
    }
    Matrix &operator-=(const Matrix &b) {
        assert(h == b.h && w == b.w);
        for (size_t i = 0; i < data.size(); ++i) add<true>(data[i], b.data[i]);
        return *this;
    }

    Matrix operator*(const Matrix &b) const {
        assert(w == b.h);
        size_t n = h, p = w, m = b.w;
        Matrix c(n, m);
        if constexpr (matrix_product_detail::modulus<H> || matrix_product_detail::dynamic<H>) {
            firiexp_matrix_product(static_cast<const H *>(nullptr), *this, b, c, n, p, m);
            return c;
        }
        if (!n || !p || !m) return c;
        for (size_t i = 0; i < n; ++i) {
            for (size_t k = 0; k < p; ++k) {
                T x = (*this)[i][k];
                if constexpr (is_same_v<H, SemiRing<T>> && is_integral_v<T> &&
                              !is_same_v<T, bool> && sizeof(T) <= 8) {
                    if (!x) continue;
                }
                for (size_t j = 0; j < m; ++j) add(c[i][j], H::mul(x, b[k][j]));
            }
        }
        return c;
    }
    Matrix &operator*=(const Matrix &b) { return *this = *this * b; }

    Matrix pow(long long n) const {
        assert(n >= 0 && h == w);
        if (!n) return I(h);
        Matrix a = *this;
        while (!(n & 1)) {
            a *= a;
            n >>= 1;
        }
        if (n == 1) return a;
        Matrix res = a;
        while ((n >>= 1)) {
            a *= a;
            if (n & 1) res *= a;
        }
        return res;
    }
    vector<T> pow_apply(long long n, const vector<T> &v) const {
        assert(n >= 0 && height() == width() && v.size() == width());
        if (n == 0) return v;
        auto apply = [](const Matrix &a, const vector<T> &x) {
            vector<T> result(x.size(), H::zero());
            for (size_t i = 0; i < x.size(); ++i) {
                for (size_t j = 0; j < x.size(); ++j) add(result[i], H::mul(a[i][j], x[j]));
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
        return {std::move(power), std::move(sum)};
    }
    friend Matrix operator+(Matrix a, const Matrix &b) { a += b; return a; }
    friend Matrix operator-(Matrix a, const Matrix &b) { a -= b; return a; }
};

template<class H>
using matrix = Matrix<H>;

#endif

/**
 * @brief 動的サイズの行列(Matrix)
 */
