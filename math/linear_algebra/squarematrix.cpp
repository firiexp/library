#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SQUAREMATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SQUAREMATRIX_CPP

#include "../internal/matrix_product.cpp"

template<class H, size_t SIZE>
struct SquareMatrix {
    using T = typename H::T;
    using ar = array<T, SIZE>;
    using mat = array<ar, SIZE>;
    mat A;

private:
    static constexpr unsigned mod = matrix_product_detail::modulus<H>;
    static constexpr bool modular = matrix_product_detail::modular<H>;
    static constexpr bool integer = is_same_v<H, SemiRing<T>> && is_integral_v<T> &&
                                    !is_same_v<T, bool> && sizeof(T) <= 8;
    using Wide = unsigned long long;

    static void row_product(const ar &x, const mat &b, ar &out, size_t n) {
        if constexpr (modular) {
            unsigned m = T::get_mod();
            if (m == 1) return;
            Wide limit = (~Wide(0) - (m - 1)) / (Wide(m - 1) * (m - 1));
            array<Wide, SIZE> sums;
            fill_n(sums.begin(), n, 0);
            size_t terms = 0;
            for (size_t i = 0; i < n; ++i) {
                Wide u = x[i].value();
                if (!u) continue;
                if (terms == limit) {
                    for (size_t j = 0; j < n; ++j) sums[j] %= m;
                    terms = 0;
                }
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 4
#endif
                for (size_t j = 0; j < n; ++j) sums[j] += u * b[i][j].value();
                ++terms;
            }
            for (size_t j = 0; j < n; ++j) out[j].value() = sums[j] % m;
        } else {
            fill_n(out.begin(), n, H::zero());
            for (size_t i = 0; i < n; ++i) {
                using X = conditional_t<is_trivially_copyable_v<T> && sizeof(T) <= 8, T, const T &>;
                X a = x[i];
                if constexpr (integer) if (!a) continue;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 4
#endif
                for (size_t j = 0; j < n; ++j) H::add(out[j], H::mul(a, b[i][j]));
            }
        }
    }

    template<class Rows>
    static bool sparse(const Rows &a, size_t n) {
        size_t count = 0;
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j) count += a[i][j].value() != 0;
            if (count > n * n / 32) return false;
        }
        return true;
    }

    void multiply(const SquareMatrix &b, SquareMatrix &out, size_t n) const {
        if constexpr (modular) {
            if constexpr (mod == 1) return;
            if constexpr (mod >= 2 && SIZE < 8 && SIZE <= ~Wide(0) / (mod - 1) / (mod - 1)) {
                for (size_t i = 0; i < n; ++i) {
                    for (size_t j = 0; j < n; ++j) {
                        Wide sum = 0;
                        for (size_t k = 0; k < n; ++k) sum += Wide(A[i][k].value()) * b[k][j].value();
                        out[i][j].value() = sum % mod;
                    }
                }
                return;
            }
            if (n < 32 || !sparse(A, n)) {
                matrix_product_detail::multiply<H>(A, b.A, out.A, n, n, n);
                return;
            }
        }
        for (size_t i = 0; i < n; ++i) row_product(A[i], b.A, out[i], n);
    }

    void copy_into(SquareMatrix &out, size_t n) const {
        assert(n <= SIZE);
        for (size_t i = 0; i < n; ++i) copy_n(A[i].begin(), n, out[i].begin());
    }
    template<bool Subtract = false>
    void add(const SquareMatrix &b, size_t n) {
        for (size_t i = 0; i < n; ++i)
            for (size_t j = 0; j < n; ++j) matrix_product_detail::accumulate<H, Subtract>(A[i][j], b[i][j]);
    }

    SquareMatrix pow_positive(long long k, size_t dim) const {
        SquareMatrix res;
        if (k == 1) {
            copy_into(res, dim);
            return res;
        }
        SquareMatrix buf;
        SquareMatrix *power = &res, *tmp = &buf;
        int bit = 62 - __builtin_clzll(k);
        if ((bit ^ __builtin_parityll(k)) & 1) swap(power, tmp);
        copy_into(*power, dim);
        for (; bit >= 0; --bit) {
            power->multiply(*power, *tmp, dim);
            swap(power, tmp);
            if ((k >> bit) & 1) {
                multiply(*power, *tmp, dim);
                swap(power, tmp);
            }
        }
        return res;
    }

public:
    SquareMatrix() {
        if constexpr (matrix_product_detail::dynamic<H>) assert(T::get_mod());
        if constexpr (!modular) for (auto &row : A) row.fill(H::zero());
    }
    static SquareMatrix I(size_t n = SIZE) {
        assert(n <= SIZE);
        SquareMatrix x;
        for (size_t i = 0; i < n; ++i) x[i][i] = H::one();
        return x;
    }

    const ar &operator[](size_t i) const { assert(i < SIZE); return A[i]; }
    ar &operator[](size_t i) { assert(i < SIZE); return A[i]; }

    friend ar operator*(const ar &x, const SquareMatrix &b) {
        ar out;
        row_product(x, b.A, out, SIZE);
        return out;
    }
    friend ar &operator*=(ar &x, const SquareMatrix &b) { return x = x * b; }

    SquareMatrix &operator+=(const SquareMatrix &b) {
        add(b, SIZE);
        return *this;
    }
    SquareMatrix &operator-=(const SquareMatrix &b) {
        add<true>(b, SIZE);
        return *this;
    }
    SquareMatrix operator+(const SquareMatrix &b) const {
        SquareMatrix c = *this;
        c += b;
        return c;
    }
    SquareMatrix operator-(const SquareMatrix &b) const {
        SquareMatrix c = *this;
        c -= b;
        return c;
    }
    SquareMatrix operator*(const SquareMatrix &b) const {
        SquareMatrix c;
        multiply(b, c, SIZE);
        return c;
    }
    SquareMatrix &mul_assign(const SquareMatrix &b, size_t n = SIZE) {
        assert(n <= SIZE);
        SquareMatrix c;
        multiply(b, c, n);
        return *this = std::move(c);
    }
    SquareMatrix &operator*=(const SquareMatrix &b) { return mul_assign(b); }

    SquareMatrix pow(long long k, size_t dim = SIZE) const {
        assert(k >= 0 && dim <= SIZE);
        if (k == 0) return I(dim);
        if (k == 1 && dim == SIZE) return *this;
        return pow_positive(k, dim);
    }
    pair<SquareMatrix, SquareMatrix> pow_sum(long long k, size_t dim = SIZE) const {
        assert(k >= 0 && dim <= SIZE);
        if (k == 0) return {I(dim), SquareMatrix()};
        SquareMatrix a, b, sum = I(dim);
        copy_into(a, dim);
        SquareMatrix *power = &a, *tmp = &b;
        for (int bit = 62 - __builtin_clzll(k); bit >= 0; --bit) {
            power->multiply(sum, *tmp, dim);
            sum.add(*tmp, dim);
            power->multiply(*power, *tmp, dim);
            swap(power, tmp);
            if ((k >> bit) & 1) {
                sum.add(*power, dim);
                multiply(*power, *tmp, dim);
                swap(power, tmp);
            }
        }
        return {std::move(*power), std::move(sum)};
    }
};

#endif

/**
 * @brief 固定サイズの半環行列
 */
