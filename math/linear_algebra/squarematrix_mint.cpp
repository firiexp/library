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

private:
    static constexpr unsigned mod = mint::get_mod();
    static constexpr size_t block = !FIRIEXP_HAS_X86_SIMD || mod > (1u << 31) || SIZE < 8
        ? 1 : SIZE == 8 ? 8 : 16;

public:
    class PreparedMul {
        friend struct SquareMatrixMint;
        static constexpr size_t stride = (SIZE + block - 1) / block * block;
        array<uint, stride * SIZE> data;
        size_t dim = 0, width = 1;

    public:
        PreparedMul() = default;
        PreparedMul(const PreparedMul &b) { *this = b; }
        PreparedMul &operator=(const PreparedMul &b) {
            if (this == &b) return *this;
            dim = b.dim;
            width = b.width;
            for (size_t j = 0; j < dim; j += width) {
                size_t offset = j * (width == 1 ? SIZE : dim);
                copy_n(b.data.begin() + offset, dim * width, data.begin() + offset);
            }
            return *this;
        }
    };

    class MatrixMulScratch : public PreparedMul {
        friend struct SquareMatrixMint;
        array<uint, SIZE> row{};
        array<ar, block / 2> left;
    };

    class VecMulScratch : public PreparedMul {
        friend struct SquareMatrixMint;
        array<uint, SIZE> res{};
        array<ar, block == 1 ? 0 : 1> source;
    };

    mat A;
private:
    using Dot = squarematrix_mint_detail::FixedModDotProduct<mod>;

#if FIRIEXP_HAS_X86_SIMD
    using Block = squarematrix_mint_detail::ModularMatrixBlock<mod>;

    template<size_t W>
    void pack(PreparedMul &b, size_t n) const {
        b.width = W;
        for (size_t j = 0; j < n; j += W) {
            size_t cols = min(W, n - j);
            for (size_t k = 0; k < n; ++k) {
                uint *dst = b.data.data() + j * n + W * k;
                for (size_t t = 0; t < cols; ++t) dst[t] = A[k][j + t].value();
                for (size_t t = cols; t < W; ++t) dst[t] = 0;
            }
        }
    }

    template<size_t W>
    void packed(const PreparedMul &b, MatrixMulScratch &s, size_t n) {
        constexpr size_t R = W / 2;
        for (size_t i = 0; i < n; i += R) {
            size_t rows = min(R, n - i);
            const T *x[R];
            T *z[R];
            for (size_t r = 0; r < R; ++r) {
                size_t u = r < rows ? r : 0;
                if (r < rows) copy_n(A[i + r].begin(), n, s.left[r].begin());
                x[r] = s.left[u].data();
            }
            for (size_t j = 0; j < n; j += W) {
                size_t cols = min(W, n - j);
                for (size_t r = 0; r < rows; ++r) z[r] = A[i + r].data() + j;
                const uint *y = b.data.data() + j * b.dim;
                if constexpr (W == 16) Block::block16(x, y, z, rows, cols, n, mod);
                else Block::block8(x, y, z, rows, cols, n, mod);
            }
        }
    }

    template<size_t W>
    static ar &packed_vec(ar &v, const PreparedMul &b, ar &source, size_t n) {
        copy_n(v.begin(), n, source.begin());
        const T *x = source.data();
        for (size_t j = 0; j < n; j += W) {
            size_t cols = min(W, n - j);
            T *z = v.data() + j;
            const uint *y = b.data.data() + j * b.dim;
            if constexpr (W == 16) Block::template block16<1>(&x, y, &z, 1, cols, n, mod);
            else Block::template block8<1>(&x, y, &z, 1, cols, n, mod);
        }
        fill(v.begin() + n, v.end(), T());
        return v;
    }
#endif

    static void scalar_row(ar &v, const PreparedMul &b, array<uint, SIZE> &row, size_t n) {
        if constexpr (SIZE <= 4 && SIZE <= Dot::safe_terms) {
            if (n == SIZE) {
                for (size_t j = 0; j < SIZE; ++j) {
                    ull sum = 0;
                    for (size_t k = 0; k < SIZE; ++k) sum += ull(v[k].value()) * b.data[j * SIZE + k];
                    row[j] = sum % mod;
                }
                for (size_t j = 0; j < SIZE; ++j) v[j].value() = row[j];
                return;
            }
        }
        if (n <= min<size_t>(SIZE, 32) && n <= Dot::safe_terms) {
            size_t j = 0;
            if (n >= 4) {
                for (; j + 1 < n; j += 2) {
                    const uint *x = b.data.data() + j * SIZE;
                    ull a = 0, c = 0;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 4
#endif
                    for (size_t k = 0; k < n; ++k) {
                        ull t = v[k].value();
                        a += t * x[k];
                        c += t * x[SIZE + k];
                    }
                    row[j] = a % mod;
                    row[j + 1] = c % mod;
                }
            }
            for (; j < n; ++j) {
                ull sum = 0;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 4
#endif
                for (size_t k = 0; k < n; ++k) sum += ull(v[k].value()) * b.data[j * SIZE + k];
                row[j] = sum % mod;
            }
            for (size_t j = 0; j < n; ++j) v[j].value() = row[j];
        } else {
            for (size_t j = 0; j < n; ++j) row[j] = v[j].value();
            Dot::row(row.data(), b.data.data(), SIZE, n, n, v.data());
        }
    }

    void product(const PreparedMul &b, MatrixMulScratch &s, size_t n) {
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (block == 16) if (b.width == 16) return packed<16>(b, s, n);
        if constexpr (block >= 8) if (b.width == 8) return packed<8>(b, s, n);
#endif
        for (size_t i = 0; i < n; ++i) scalar_row(A[i], b, s.row, n);
    }

    void mul_assign_prepared_impl(const PreparedMul &b, MatrixMulScratch &s, size_t n, bool clear_unused) {
        assert(n <= b.dim && b.dim <= SIZE);
        product(b, s, n);
        if (clear_unused && n < SIZE) {
            for (size_t i = 0; i < n; ++i) fill(A[i].begin() + n, A[i].end(), T());
            for (size_t i = n; i < SIZE; ++i) A[i].fill(T());
        }
    }

public:
    SquareMatrixMint() = default;

    static SquareMatrixMint I(size_t n = SIZE) {
        assert(n <= SIZE);
        SquareMatrixMint x;
        for (size_t i = 0; i < n; ++i) x[i][i] = 1;
        return x;
    }

    friend ar &operator*=(ar &x, const SquareMatrixMint &b) { return b.mul_vec_assign(x); }
    friend ar operator*(ar x, const SquareMatrixMint &b) { b.mul_vec_assign(x); return x; }

    void prepare_mul(PreparedMul &b, size_t n = SIZE) const {
        assert(n <= SIZE);
        b.dim = n;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (block == 16) if (n >= 9 && FIRIEXP_SIMD_HAS_AVX512F()) return pack<16>(b, n);
        if constexpr (block >= 8) if (n >= 8 && FIRIEXP_SIMD_HAS_AVX2()) return pack<8>(b, n);
#endif
        b.width = 1;
        Dot::transpose_raw(A, b.data.data(), n, n, SIZE);
    }

    void prepare_vec_mul(PreparedMul &b, size_t n = SIZE) const { prepare_mul(b, n); }

    ar &mul_vec_assign(ar &x, size_t n = SIZE) const {
        assert(n <= SIZE);
        array<ull, SIZE> sums;
        if (n <= 8 && n <= Dot::safe_terms) {
            for (size_t j = 0; j < n; ++j) {
                ull sum = 0;
                for (size_t i = 0; i < n; ++i) sum += ull(x[i].value()) * A[i][j].value();
                sums[j] = sum % mod;
            }
        } else {
            fill_n(sums.begin(), n, 0);
            for (size_t k = 0; k < n;) {
                size_t end = k + min<ull>(n - k, Dot::safe_terms);
                for (; k < end; ++k) {
                    ull u = x[k].value();
                    if (!u) continue;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 4
#endif
                    for (size_t j = 0; j < n; ++j) sums[j] += u * A[k][j].value();
                }
                for (size_t j = 0; j < n; ++j) sums[j] %= mod;
            }
        }
        for (size_t j = 0; j < n; ++j) x[j].value() = sums[j];
        fill(x.begin() + n, x.end(), T());
        return x;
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
        assert(n <= prepared.dim && prepared.dim <= SIZE);
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (block == 16)
            if (prepared.width == 16) return packed_vec<16>(x, prepared, scratch.source[0], n);
        if constexpr (block >= 8)
            if (prepared.width == 8) return packed_vec<8>(x, prepared, scratch.source[0], n);
#endif
        scalar_row(x, prepared, scratch.res, n);
        fill(x.begin() + n, x.end(), T());
        return x;
    }

public:
    const ar &operator[](size_t i) const { assert(i < SIZE); return A[i]; }
    ar &operator[](size_t i) { assert(i < SIZE); return A[i]; }

    SquareMatrixMint &operator+=(const SquareMatrixMint &B) {
        add(B, SIZE);
        return *this;
    }

    SquareMatrixMint &operator-=(const SquareMatrixMint &B) {
        add<true>(B, SIZE);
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

private:
    void copy_into(SquareMatrixMint &b, size_t n) const {
        for (size_t i = 0; i < n; ++i) copy_n(A[i].begin(), n, b[i].begin());
    }

    SquareMatrixMint prefix(size_t n) const {
        SquareMatrixMint res;
        copy_into(res, n);
        return res;
    }

    template<bool subtract = false>
    void add(const SquareMatrixMint &b, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j) {
                if constexpr (mod > (1u << 31)) {
                    uint &x = A[i][j].value(), y = b[i][j].value();
                    ull z = ull(x) + (subtract ? mod - y : y);
                    x = uint(z >= mod ? z - mod : z);
                } else if constexpr (subtract) A[i][j] -= b[i][j];
                else A[i][j] += b[i][j];
            }
        }
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    SquareMatrixMint binary(ull k, size_t n) const {
        SquareMatrixMint a = *this, res;
        MatrixMulScratch scratch;
        bool started = false;
        for (; k; k >>= 1) {
            if (k > 1 || started) a.prepare_mul(scratch, n);
            if (k & 1) {
                if (started) res.mul_assign_prepared(scratch, n, false);
                else {
                    a.copy_into(res, n);
                    started = true;
                }
            }
            if (k > 1) a.mul_assign_prepared(scratch, n, false);
        }
        return res;
    }

    static int window(ull k, int &bit) {
        int low = max(bit - 2, 0);
        while (((k >> low) & 1) == 0) ++low;
        int odd = int((k >> low) & ((2u << (bit - low)) - 1));
        bit = low - 1;
        return odd >> 1;
    }

    SquareMatrixMint window_pow(ull k, size_t n, int bit, int first, int last, unsigned mask) const {
        constexpr bool large = sizeof(PreparedMul) > (1u << 18);
        conditional_t<large, vector<PreparedMul>, array<PreparedMul, 4>> odd;
        if constexpr (large) odd.resize(last + 1);
        MatrixMulScratch scratch;
        SquareMatrixMint cur = *this, res;
        prepare_mul(odd[0], n);
        cur.mul_assign_prepared(odd[0], scratch, n, false);
        cur.prepare_mul(scratch, n);
        copy_into(cur, n);
        if (first == 0) copy_into(res, n);
        for (int i = 1; i <= last; ++i) {
            cur.mul_assign_prepared(scratch, n, false);
            if (i == first) cur.copy_into(res, n);
            if (mask >> i & 1) cur.prepare_mul(odd[i], n);
        }

        while (bit >= 0) {
            int high = bit, idx = -1;
            if ((k >> bit) & 1) idx = window(k, bit);
            else --bit;
            while (high-- > bit) {
                res.prepare_mul(scratch, n);
                res.mul_assign_prepared(scratch, n, false);
            }
            if (idx >= 0) res.mul_assign_prepared(odd[idx], scratch, n, false);
        }
        return res;
    }

public:
    SquareMatrixMint pow(ll k, size_t n = SIZE) const {
        assert(k >= 0 && n <= SIZE);
        if (!k || !n) return I(n);
        if (k == 1) return n == SIZE ? *this : prefix(n);
        int top = 63 - __builtin_clzll(k), bit = top;
        int first = window(k, bit), last = first, count = bit + 1;
        unsigned mask = 0;
        for (int i = bit; i >= 0;) {
            if ((k >> i) & 1) {
                int idx = window(k, i);
                last = max(last, idx);
                mask |= 1u << idx;
                ++count;
            } else --i;
        }
        if (!last || count + last + 1 >= top + __builtin_popcountll(k) - 1) return binary(k, n);
        return window_pow(k, n, bit, first, last, mask);
    }

    pair<SquareMatrixMint, SquareMatrixMint> pow_sum(ll k, size_t n = SIZE) const {
        assert(k >= 0 && n <= SIZE);
        if (!k || !n) return {I(n), SquareMatrixMint()};
        SquareMatrixMint power, sum = I(n);
        copy_into(power, n);
        if (k == 1) return {std::move(power), std::move(sum)};
        MatrixMulScratch scratch;
        PreparedMul base;
        prepare_mul(base, n);
        SquareMatrixMint tmp;
        for (int bit = 62 - __builtin_clzll(k); bit >= 0; --bit) {
            power.copy_into(tmp, n);
            sum.prepare_mul(scratch, n);
            tmp.mul_assign_prepared(scratch, n, false);
            sum.add(tmp, n);
            power.prepare_mul(scratch, n);
            power.mul_assign_prepared(scratch, n, false);
            if ((k >> bit) & 1) {
                sum.add(power, n);
                power.mul_assign_prepared(base, scratch, n, false);
            }
        }
        return {std::move(power), std::move(sum)};
    }
    SquareMatrixMint operator+(const SquareMatrixMint &B) const { SquareMatrixMint c = *this; c += B; return c; }
    SquareMatrixMint operator-(const SquareMatrixMint &B) const { SquareMatrixMint c = *this; c -= B; return c; }
    SquareMatrixMint operator*(const SquareMatrixMint &B) const { SquareMatrixMint c = *this; c *= B; return c; }
};

#endif

/**
 * @brief 固定サイズの正方行列(固定 mod の mint 専用)
 */
