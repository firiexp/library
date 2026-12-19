#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
namespace nested_matrix {
#include "../math/linear_algebra/matrix.cpp"
}
#undef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_CPP

using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
static const int MOD = 998244353;
#include "../util/basic/fastio.cpp"
#include "../math/linear_algebra/matrix_determinant.cpp"
#include "../math/linear_algebra/matrix.cpp"
#include "../math/linear_algebra/squarematrix.cpp"
#include "../math/linear_algebra/squarematrix_mint.cpp"

struct BooleanRing {
    using T = int;
    static T zero() { return 0; }
    static T one() { return 1; }
    static T mul(T a, T b) { return a && b; }
    static void add(T &a, T b) { a = a || b; }
};

template<bool Maximum>
struct Tropical {
    using T = ll;
    static T zero() { return Maximum ? -(1LL << 60) : 1LL << 60; }
    static T one() { return 0; }
    static T mul(T a, T b) { return a == zero() || b == zero() ? zero() : a + b; }
    static void add(T &a, T b) { a = Maximum ? max(a, b) : min(a, b); }
};

template<bool Maximum>
void tropical_check() {
    using H = Tropical<Maximum>;
    mt19937 rng(34);
    assert(Matrix<H>(0).A.empty());
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % 4, m = 1 + rng() % 4, k = 1 + rng() % 4;
        Matrix<H> a(n, m), b(m, k);
        for (auto &row : a.A) for (ll &x : row) {
            assert(x == H::zero());
            if (rng() % 3) x = int(rng() % 15) - 7;
        }
        for (auto &row : b.A) for (ll &x : row) {
            assert(x == H::zero());
            if (rng() % 3) x = int(rng() % 15) - 7;
        }
        auto product = a * b;
        for (int i = 0; i < n; ++i) for (int j = 0; j < k; ++j) {
            ll expected = H::zero();
            for (int t = 0; t < m; ++t) {
                if (a[i][t] == H::zero() || b[t][j] == H::zero()) continue;
                ll candidate = a[i][t] + b[t][j];
                expected = Maximum ? max(expected, candidate) : min(expected, candidate);
            }
            assert(product[i][j] == expected);
        }
        Matrix<H> square(n);
        for (auto &row : square.A) for (ll &x : row) {
            assert(x == H::zero());
            if (rng() % 3) x = int(rng() % 15) - 7;
        }
        // Enumerate walks directly, without matrix multiplication.
        for (int length = 0; length <= 4; ++length) {
            auto power = square.pow(length);
            for (int start = 0; start < n; ++start) {
                vector<ll> expected(n, H::zero());
                auto walk = [&](auto &&self, int v, int remaining, ll cost) -> void {
                    if (remaining == 0) {
                        expected[v] = Maximum ? max(expected[v], cost) : min(expected[v], cost);
                        return;
                    }
                    for (int to = 0; to < n; ++to)
                        if (square[v][to] != H::zero()) self(self, to, remaining - 1, cost + square[v][to]);
                };
                walk(walk, start, length, 0);
                assert(power[start] == expected);
            }
        }
        auto self = square;
        self *= self;
        assert(self.A == square.pow(2).A);
    }
}

template<class H>
void power_check() {
    mt19937 rng(110);
    assert((SquareMatrix<H, 0>().pow(0).A.empty()));
    assert((SquareMatrix<H, 0>().pow(8).A.empty()));
    for (int n = 0; n <= 6; ++n) for (int tc = 0; tc < 20; ++tc) {
        Matrix<H> a(n), expected = Matrix<H>::I(n);
        SquareMatrix<H, 6> fixed;
        for (auto &row : fixed.A) for (auto &x : row) x = H::one();
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
            fixed[i][j] = a[i][j] = is_same_v<H, BooleanRing> ? int(rng() % 2) : int(rng() % 15) - 7;
        auto original = fixed.A;
        for (int exponent = 0; exponent <= 33; ++exponent) {
            auto dynamic_power = a.pow(exponent);
            auto fixed_power = fixed.pow(exponent, n);
            assert(dynamic_power.A == expected.A);
            for (int i = 0; i < 6; ++i) for (int j = 0; j < 6; ++j)
                assert(fixed_power[i][j] == (i < n && j < n ? expected[i][j] : H::zero()));
            expected *= a;
        }
        assert(fixed.A == original);
    }
}

struct CountedRing {
    using T = ll;
    inline static int products = 0;
    static T zero() { return 0; }
    static T one() { return 1; }
    static T mul(T a, T b) { ++products; return a * b; }
    static void add(T &a, T b) { a += b; }
};

void product_count_check() {
    Matrix<CountedRing> a(1);
    SquareMatrix<CountedRing, 1> b;
    a[0][0] = b[0][0] = 1;
    for (auto [exponent, count] : vector<pair<ll, int>>{
             {0, 0}, {1, 0}, {2, 1}, {3, 2}, {7, 4}, {8, 3}, {9, 4}, {1000000000000000000LL, 82}}) {
        CountedRing::products = 0;
        assert(a.pow(exponent)[0][0] == 1);
        assert(CountedRing::products == count);
        CountedRing::products = 0;
        assert(b.pow(exponent)[0][0] == 1);
        assert(CountedRing::products == count);
    }
    a[0][0] = b[0][0] = LLONG_MAX;
    assert(a.pow(1)[0][0] == LLONG_MAX);
    assert(b.pow(1)[0][0] == LLONG_MAX);
}

void mint_power_check() {
    mt19937 rng(268);
    for (int n = 0; n <= 6; ++n) for (int trial = 0; trial < 20; ++trial) {
        SquareMatrixMint<6> a;
        for (auto &row : a.A) for (auto &x : row) x = rng() % MOD;
        auto original = a.A;
        SquareMatrixMint<6>::mat expected{};
        for (int i = 0; i < n; ++i) expected[i][i] = 1;
        for (int k = 0; k <= 33; ++k) {
            assert(a.pow(k, n).A == expected);
            SquareMatrixMint<6>::mat next{};
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j)
                    for (int t = 0; t < n; ++t)
                        next[i][j] += expected[i][t] * a[t][j];
            expected = next;
        }
        assert(a.A == original);
    }
}

mint permutation_determinant(const Matrix<SemiRing<mint>> &a) {
    int n = a.height();
    vector<int> p(n);
    iota(p.begin(), p.end(), 0);
    mint result = 0;
    do {
        mint term = 1;
        int inversions = 0;
        for (int i = 0; i < n; ++i) {
            term *= a[i][p[i]];
            for (int j = 0; j < i; ++j) inversions += p[j] > p[i];
        }
        result += inversions % 2 ? -term : term;
    } while (next_permutation(p.begin(), p.end()));
    return result;
}

void determinant_check() {
    mt19937 rng(35);
    for (int n = 0; n <= 5; ++n) {
        vector<int> p(n);
        iota(p.begin(), p.end(), 0);
        do {
            Matrix<SemiRing<mint>> a(n);
            for (int i = 0; i < n; ++i) a[i][p[i]] = 1;
            mint expected = permutation_determinant(a);
            assert(matrix_determinant(a.A) == expected);
        } while (next_permutation(p.begin(), p.end()));
        for (int tc = 0; tc < 200; ++tc) {
            Matrix<SemiRing<mint>> a(n);
            for (auto &row : a.A) for (auto &x : row) x = int(rng() % 7) - 3;
            if (n > 1 && tc % 3 == 0) a[0] = a[1];
            mint expected = permutation_determinant(a);
            assert(matrix_determinant(a.A) == expected);
        }
    }
}

template<unsigned Mod>
using FixedMatrix = Matrix<SemiRing<modint<Mod>>>;

template<unsigned Mod>
FixedMatrix<Mod> reference_product(const FixedMatrix<Mod> &a, const FixedMatrix<Mod> &b) {
    FixedMatrix<Mod> result(a.height(), b.width());
    for (size_t i = 0; i < a.height(); ++i) {
        for (size_t j = 0; j < b.width(); ++j) {
            ull sum = 0;
            for (size_t k = 0; k < a.width(); ++k) {
                sum = (sum + ull(a[i][k].value()) * b[k][j].value()) % Mod;
            }
            result[i][j].value() = sum;
        }
    }
    return result;
}

template<unsigned Mod>
void fixed_product_check() {
    mt19937 rng(484);
    auto fill = [&](auto &a) {
        for (auto &row : a.A) for (auto &x : row) x.value() = rng() % Mod;
    };
    for (int p : {0, 1, 3, 4, 5, 7, 8, 9, 17, 18, 19, 35, 36, 37, 63, 64, 65, 127, 128, 129}) {
        for (int m : {0, 1, 2, 5, 8, 16, 17}) {
            FixedMatrix<Mod> a(17, p), b(p, m);
            fill(a);
            fill(b);
            assert((a * b).A == reference_product(a, b).A);
            for (auto &row : a.A) for (auto &x : row) x.value() = Mod - 1;
            for (auto &row : b.A) for (auto &x : row) x.value() = Mod - 1;
            assert((a * b).A == reference_product(a, b).A);
        }
    }
    FixedMatrix<Mod> a(19);
    fill(a);
    SquareMatrix<SemiRing<modint<Mod>>, 21> square;
    for (int i = 0; i < 19; ++i) for (int j = 0; j < 19; ++j) square[i][j] = a[i][j];
    auto expected = FixedMatrix<Mod>::I(19);
    for (int k = 0; k <= 8; ++k) {
        assert(a.pow(k).A == expected.A);
        auto power = square.pow(k, 19);
        for (int i = 0; i < 21; ++i) {
            for (int j = 0; j < 21; ++j) {
                assert(power[i][j] == (i < 19 && j < 19 ? expected[i][j] : modint<Mod>(0)));
            }
        }
        expected = reference_product(expected, a);
    }
    for (int i = 0; i < 4; ++i) {
        expected = reference_product(a, a);
        a *= a;
        assert(a.A == expected.A);
    }
    FixedMatrix<Mod> lhs(67, 193), rhs(193, 83);
    fill(lhs);
    fill(rhs);
    assert((lhs * rhs).A == reference_product(lhs, rhs).A);
    constexpr auto batch = matrix_product_detail::FixedModDotProduct<Mod>::batch;
    for (auto &row : lhs.A) {
        for (size_t j = 0; j < row.size(); ++j) row[j].value() = j < batch ? 0 : Mod - 1;
        row[0] = 1;
    }
    for (auto &row : rhs.A) for (auto &x : row) x.value() = Mod - 1;
    assert((lhs * rhs).A == reference_product(lhs, rhs).A);
}

struct NegativeProduct : SemiRing<mint> {
    static mint mul(mint a, mint b) { return -(a * b); }
    static mint one() { return -1; }
};

void custom_mint_ring_check() {
    Matrix<NegativeProduct> a(19), b(19);
    for (auto &row : a.A) for (auto &x : row) x = 1;
    for (auto &row : b.A) for (auto &x : row) x = 2;
    auto c = a * b;
    for (const auto &row : c.A) for (auto x : row) assert(x == mint(-38));
    SquareMatrix<NegativeProduct, 19> x;
    for (auto &row : x.A) row.fill(1);
    x *= x;
    for (const auto &row : x.A) for (auto value : row) assert(value == mint(-19));
}

int main() {
    assert(nested_matrix::Matrix<nested_matrix::SemiRing<mint>>::I(1)[0][0] == 1);
    fixed_product_check<1>();
    fixed_product_check<2>();
    fixed_product_check<998244353>();
    fixed_product_check<1000000007>();
    fixed_product_check<(1u << 30) - 1>();
    fixed_product_check<(1u << 30)>();
    fixed_product_check<(1u << 31)>();
    custom_mint_ring_check();
    tropical_check<false>();
    tropical_check<true>();
    power_check<SemiRing<mint>>();
    power_check<Tropical<false>>();
    power_check<Tropical<true>>();
    power_check<BooleanRing>();
    mint_power_check();
    product_count_check();
    determinant_check();
}
