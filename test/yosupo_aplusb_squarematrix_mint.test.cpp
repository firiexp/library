#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;

#include "../math/linear_algebra/squarematrix_mint.cpp"

using Mat = SquareMatrixMint<37>;
using Row = Mat::ar;

static_assert(is_same_v<decltype(declval<Row &>() *= declval<const Mat &>()), Row &>);

inline Row product(const Row &v, const Mat &b, int n) {
    Row y{};
    for (int j = 0; j < n; ++j) {
        ull sum = 0;
        for (int k = 0; k < n; ++k) sum = (sum + ull(v[k].value()) * b[k][j].value()) % MOD;
        y[j].value() = sum;
    }
    return y;
}

inline Mat product(const Mat &a, const Mat &b, int n) {
    Mat c;
    for (int i = 0; i < n; ++i) c[i] = product(a[i], b, n);
    return c;
}

inline void prepared_check(const Mat &a, Mat b, int length) {
    Mat::PreparedMul prepared;
    Mat::MatrixMulScratch work;
    Mat::VecMulScratch vec;
    Mat original = b;
    b.prepare_mul(prepared, length);
    auto right = prepared;
    b.prepare_mul(prepared, 0);
    b.prepare_mul(work, length);
    b.prepare_vec_mul(vec, length);
    auto copied = work;
    Mat::VecMulScratch assigned;
    assigned = vec;
    prepared = right;
    auto assign = [](auto &a, const auto &b) { a = b; };
    assign(prepared, prepared);
    b = Mat::I();
    for (int n : {length, length / 2, max(0, length - 1), 0}) {
        auto expected = product(a, original, n);
        auto v = product(a[0], original, n);
        Mat x = a;
        auto &ref = x.mul_assign_prepared(right, work, n);
        assert(&ref == &x && x.A == expected.A);
        x = a;
        x.mul_assign_prepared(copied, n);
        assert(x.A == expected.A);
        x = a;
        x.mul_assign_prepared(work, n);
        assert(x.A == expected.A);
        x = a;
        x.mul_assign_prepared(vec, work, n);
        assert(x.A == expected.A);
        x = a;
        x.mul_assign_prepared(work, n, false);
        for (int i = 0; i < 37; ++i) for (int j = 0; j < 37; ++j)
            assert(x[i][j] == (i < n && j < n ? expected[i][j] : a[i][j]));
        assert(b.mul_vec_prepared(a[0], right, vec, n) == v);
        assert(b.mul_vec_prepared(a[0], vec, n) == v);
        assert(b.mul_vec_prepared(a[0], assigned, n) == v);
        assert(b.mul_vec_prepared(a[0], prepared, vec, n) == v);
        Row y = a[0];
        auto &row = b.mul_vec_assign_prepared(y, work, vec, n);
        assert(&row == &y && y == v);
        y = a[0];
        b.mul_vec_assign_prepared(y, vec, n);
        assert(y == v);
    }
}

inline void partial_check(const Mat &a, const Mat &b, int n) {
    Mat::MatrixMulScratch work;
    Mat::VecMulScratch vec;
    auto c = product(a, b, n);
    auto v = product(a[0], b, n);
    Mat x = a;
    x.mul_assign(b, work, n);
    assert(x.A == c.A);
    x = a;
    x.mul_assign(x, n);
    assert(x.A == product(a, a, n).A);
    assert(b.mul_vec(a[0], n) == v);
    assert(b.mul_vec(a[0], vec, n) == v);
    auto y = a[0];
    b.mul_vec_assign(y, vec, n);
    assert(y == v);
    Mat p = Mat::I(n), s;
    for (int k = 0; k <= 16; ++k) {
        auto [power, sum] = a.pow_sum(k, n);
        assert(power.A == p.A && sum.A == s.A);
        assert(a.pow(k, n).A == p.A);
        s += p;
        p = product(p, a, n);
    }
}

int main() {
    using Large = SquareMatrixMint<257>;
    Large big = Large::I();
    big[0][1] = 1;
    auto power = big.pow(65535, 3);
    assert(power[0][0] == 1 && power[0][1] == 65535 && power[256][256] == 0);
    mt19937 rng(382);
    SquareMatrixMint<0> empty;
    assert(empty.pow(0).A.empty() && empty.pow(12).A.empty());
    assert((empty * empty).A.empty());
    assert(empty.mul_vec({}).empty());
    SquareMatrixMint<1> one;
    one[0][0] = 3;
    assert(one.pow(0)[0][0] == 1 && one.pow(1)[0][0] == 3 && one.pow(5)[0][0] == 243);
    assert(one.pow(0, 0)[0][0] == 0 && one.pow(5, 0)[0][0] == 0);
    auto [one_p, one_s] = one.pow_sum(4);
    assert(one_p[0][0] == 81 && one_s[0][0] == 40);
    Mat a, b;
    for (auto &row : a.A) for (auto &x : row) x.value() = rng() % MOD;
    for (auto &row : b.A) for (auto &x : row) x.value() = (rng() & 1) ? MOD - 1 : rng() % MOD;
    assert((a + b - b).A == a.A);
    assert((a * b).A == product(a, b, 37).A);
    auto v = a[0];
    auto &y = (v *= b);
    assert(&y == &v && v == a[0] * b && v == product(a[0], b, 37));
    for (int n : {0, 1, 3, 7, 8, 9, 15, 16, 17, 18, 19, 31, 32, 33, 37}) {
        prepared_check(a, b, n);
        partial_check(a, b, n);
    }
    for (ll k : {31LL, 127LL, 54321LL, 1LL << 60, 1000000000000000000LL, numeric_limits<ll>::max()}) {
        Mat p = Mat::I(), t = a;
        for (ll e = k; e; e >>= 1) {
            if (e & 1) p = product(p, t, 37);
            if (e > 1) t = product(t, t, 37);
        }
        assert(a.pow(k).A == p.A);
    }
}
