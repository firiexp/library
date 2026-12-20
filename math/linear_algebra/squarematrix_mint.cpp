#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SQUAREMATRIX_MINT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SQUAREMATRIX_MINT_CPP

#include "../modular/modint.cpp"
#include "../../util/internal/simd.cpp"

namespace squarematrix_mint_detail {
#define FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED
#include "../internal/fixed_mod_dot_product.cpp"
#undef FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED
}

template<size_t SIZE>
struct SquareMatrixMint {
    using T = mint;
    using ar = array<T, SIZE>;
    using mat = array<ar, SIZE>;
    struct PreparedMul {
        array<uint, SIZE * SIZE> BT;
    };

    struct MatrixMulScratch : PreparedMul {
        array<uint, SIZE> row;
    };

    struct VecMulScratch : PreparedMul {
        array<uint, SIZE> res;
    };

    mat A;
private:
    using DotProduct = squarematrix_mint_detail::FixedModDotProduct<mint::get_mod()>;

    void mul_assign_prepared_impl(const PreparedMul &prepared, MatrixMulScratch &scratch, size_t n, bool clear_unused) {
        for (size_t i = 0; i < n; ++i) {
            T *row = A[i].data();
            for (size_t j = 0; j < n; ++j) scratch.row[j] = row[j].value();
            DotProduct::row(scratch.row.data(), prepared.BT.data(), SIZE, n, n, row);
            if (clear_unused) {
                for (size_t j = n; j < SIZE; ++j) row[j].value() = 0;
            }
        }
        if (clear_unused) {
            for (size_t i = n; i < SIZE; ++i) {
                for (size_t j = 0; j < SIZE; ++j) A[i][j].value() = 0;
            }
        }
    }

public:
    SquareMatrixMint() {
        for (size_t i = 0; i < SIZE; ++i) {
            for (size_t j = 0; j < SIZE; ++j) {
                A[i][j] = 0;
            }
        }
    }
    static SquareMatrixMint I(size_t n = SIZE) {
        SquareMatrixMint X;
        for (size_t i = 0; i < n; ++i) X[i][i] = 1;
        return X;
    }

    friend ar &operator*=(ar &x, const SquareMatrixMint &Y) {
        return Y.mul_vec_assign(x);
    }
    friend ar operator*(ar x, const SquareMatrixMint &Y) { return x *= Y; }

    void prepare_mul(PreparedMul &prepared, size_t n = SIZE) const {
        DotProduct::transpose_raw(A, prepared.BT.data(), n, n, SIZE);
    }

    void prepare_vec_mul(PreparedMul &prepared, size_t n = SIZE) const {
        prepare_mul(prepared, n);
    }

    ar &mul_vec_assign(ar &x, size_t n = SIZE) const {
        VecMulScratch scratch;
        prepare_vec_mul(scratch, n);
        return mul_vec_assign_prepared_impl(x, scratch, n, scratch);
    }
    ar mul_vec(ar x, size_t n = SIZE) const { return mul_vec_assign(x, n); }
    ar &mul_vec_assign(ar &x, VecMulScratch &scratch, size_t n) const {
        prepare_vec_mul(scratch, n);
        return mul_vec_assign_prepared_impl(x, scratch, n, scratch);
    }
    ar mul_vec(ar x, VecMulScratch &scratch, size_t n) const { return mul_vec_assign(x, scratch, n); }
    ar &mul_vec_assign_prepared(ar &x, VecMulScratch &scratch, size_t n) const {
        return mul_vec_assign_prepared(x, static_cast<const PreparedMul &>(scratch), scratch, n);
    }
    ar mul_vec_prepared(ar x, VecMulScratch &scratch, size_t n) const {
        return mul_vec_assign_prepared(x, scratch, n);
    }
    ar &mul_vec_assign_prepared(ar &x, const PreparedMul &prepared, VecMulScratch &scratch, size_t n) const {
        return mul_vec_assign_prepared_impl(x, prepared, n, scratch);
    }
    ar mul_vec_prepared(ar x, const PreparedMul &prepared, VecMulScratch &scratch, size_t n) const {
        return mul_vec_assign_prepared(x, prepared, scratch, n);
    }

private:
    ar &mul_vec_assign_prepared_impl(ar &x, const PreparedMul &prepared, size_t n, VecMulScratch &scratch) const {
        for (size_t j = 0; j < n; ++j) scratch.res[j] = x[j].value();
        DotProduct::row(scratch.res.data(), prepared.BT.data(), SIZE, n, n, x.data());
        for (size_t j = n; j < SIZE; ++j) x[j].value() = 0;
        return x;
    }

public:

    inline const ar &operator[](int k) const { return A.at(k); }
    inline ar &operator[](int k) { return A.at(k); }

    SquareMatrixMint &operator+=(const SquareMatrixMint &B) {
        for (size_t i = 0; i < SIZE; ++i) {
            for (size_t j = 0; j < SIZE; ++j) {
                A[i][j] += B.A[i][j];
            }
        }
        return *this;
    }

    SquareMatrixMint &operator-=(const SquareMatrixMint &B) {
        for (size_t i = 0; i < SIZE; ++i) {
            for (size_t j = 0; j < SIZE; ++j) {
                A[i][j] -= B.A[i][j];
            }
        }
        return *this;
    }

    SquareMatrixMint &mul_assign(const SquareMatrixMint &B, size_t n = SIZE) {
        MatrixMulScratch scratch;
        return mul_assign(B, scratch, n);
    }
    SquareMatrixMint &mul_assign(const SquareMatrixMint &B, MatrixMulScratch &scratch, size_t n) {
        B.prepare_mul(scratch, n);
        return mul_assign_prepared(scratch, n);
    }
    SquareMatrixMint &mul_assign_prepared(MatrixMulScratch &scratch, size_t n, bool clear_unused = true) {
        return mul_assign_prepared(static_cast<const PreparedMul &>(scratch), scratch, n, clear_unused);
    }
    SquareMatrixMint &mul_assign_prepared(const PreparedMul &prepared, MatrixMulScratch &scratch, size_t n, bool clear_unused = true) {
        mul_assign_prepared_impl(prepared, scratch, n, clear_unused);
        return *this;
    }
    SquareMatrixMint &operator*=(const SquareMatrixMint &B) { return mul_assign(B); }

    SquareMatrixMint pow(ll n, size_t dim = SIZE) const {
        assert(n >= 0 && dim <= SIZE);
        if (n == 0) return I(dim);
        const ull exp = (ull)n;
        MatrixMulScratch scratch;
        auto binary_pow = [&](ull m) {
            SquareMatrixMint a = *this, res;
            bool started = false;
            while (m > 0) {
                if (m > 1 || started) a.prepare_mul(scratch, dim);
                if (m & 1) {
                    if (started) res.mul_assign_prepared(scratch, dim, false);
                    else {
                        for (size_t i = 0; i < dim; ++i) {
                            for (size_t j = 0; j < dim; ++j) res[i][j] = a[i][j];
                        }
                        started = true;
                    }
                }
                m >>= 1;
                if (m) a.mul_assign_prepared(scratch, dim, false);
            }
            return res;
        };
        if (exp < 8) return binary_pow(exp);

        constexpr int window_bits = 3;
        constexpr size_t window_size = size_t(1) << (window_bits - 1);
        struct PowEntry {
            SquareMatrixMint mat;
            PreparedMul prepared;
        };
        array<PowEntry, window_size> odd;
        if (dim == SIZE) {
            odd[0].mat = *this;
        } else {
            for (size_t i = 0; i < dim; ++i)
                copy_n(A[i].begin(), dim, odd[0].mat[i].begin());
        }
        odd[0].mat.prepare_mul(odd[0].prepared, dim);
        if constexpr (window_size > 1) {
            SquareMatrixMint base2 = odd[0].mat;
            base2.mul_assign_prepared(odd[0].prepared, scratch, dim, false);
            base2.prepare_mul(scratch, dim);
            for (size_t i = 1; i < window_size; ++i) {
                odd[i].mat = odd[i - 1].mat;
                odd[i].mat.mul_assign_prepared(scratch, dim, false);
                odd[i].mat.prepare_mul(odd[i].prepared, dim);
            }
        }

        SquareMatrixMint res;
        bool started = false;
        for (int bit = 63 - __builtin_clzll(exp); bit >= 0;) {
            if (((exp >> bit) & 1ULL) == 0) {
                if (started) {
                    res.prepare_mul(scratch, dim);
                    res.mul_assign_prepared(scratch, dim, false);
                }
                --bit;
                continue;
            }
            int low = bit - (window_bits - 1);
            if (low < 0) low = 0;
            while (((exp >> low) & 1ULL) == 0) ++low;
            uint value = 0;
            for (int k = bit; k >= low; --k) value = (value << 1) | uint((exp >> k) & 1ULL);
            const uint idx = value >> 1;
            if (!started) {
                res = odd[idx].mat;
                started = true;
            } else {
                for (int k = low; k <= bit; ++k) {
                    res.prepare_mul(scratch, dim);
                    res.mul_assign_prepared(scratch, dim, false);
                }
                res.mul_assign_prepared(odd[idx].prepared, scratch, dim, false);
            }
            bit = low - 1;
        }
        return res;
    }
    pair<SquareMatrixMint, SquareMatrixMint> pow_sum(ll n, size_t dim = SIZE) const {
        assert(n >= 0 && dim <= SIZE);
        if (n == 0) return {I(dim), SquareMatrixMint()};
        SquareMatrixMint power, sum = I(dim);
        for (size_t i = 0; i < dim; ++i) {
            for (size_t j = 0; j < dim; ++j) power[i][j] = A[i][j];
        }
        if (n == 1) return {move(power), move(sum)};
        MatrixMulScratch scratch;
        PreparedMul base;
        prepare_mul(base, dim);
        for (int bit = 62 - __builtin_clzll(n); bit >= 0; --bit) {
            SquareMatrixMint next_sum = power;
            next_sum.mul_assign(sum, scratch, dim);
            sum += next_sum;
            power.mul_assign(power, scratch, dim);
            if ((n >> bit) & 1) {
                sum += power;
                power.mul_assign_prepared(base, scratch, dim);
            }
        }
        return {move(power), move(sum)};
    }
    SquareMatrixMint operator+(const SquareMatrixMint &B) const { return SquareMatrixMint(*this) += B; }
    SquareMatrixMint operator-(const SquareMatrixMint &B) const { return SquareMatrixMint(*this) -= B; }
    SquareMatrixMint operator*(const SquareMatrixMint &B) const { return SquareMatrixMint(*this) *= B; }
};

#endif

/**
 * @brief 固定サイズの正方行列(固定 mod の mint 専用)
 */
