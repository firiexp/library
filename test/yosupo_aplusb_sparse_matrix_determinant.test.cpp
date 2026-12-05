#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
using uint = unsigned;
constexpr int MOD = 998244353;

#include "../math/modular/modint.cpp"
#include "../math/linear_algebra/sparse_matrix_determinant.cpp"
#include "../math/linear_algebra/matrix_determinant.cpp"
#include "../math/linear_algebra/solve_linear_system.cpp"

using Dense = vector<vector<mint>>;

vector<mint> dense_minimal_polynomial(const Dense& a) {
    int n = a.size();
    Dense equations(n * n);
    vector<mint> power(n * n);
    for (int i = 0; i < n; ++i) power[i * n + i] = 1;
    for (int degree = 0; degree <= n; ++degree) {
        auto solution = solve_linear_system(equations, power, degree, false);
        if (solution) {
            auto p = solution->particular;
            for (auto& x : p) x = -x;
            p.push_back(1);
            return p;
        }
        for (int i = 0; i < n * n; ++i) equations[i].push_back(power[i]);
        vector<mint> next(n * n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                for (int k = 0; k < n; ++k) next[i * n + j] += power[i * n + k] * a[k][j];
        power.swap(next);
    }
    abort();
}

void check(const SparseMatrix<mint>& a, uint64_t seed, vector<mint> expected_poly = {}) {
    int n = a.size();
    Dense dense(n, vector<mint>(n));
    for (int i = 0; i < n; ++i)
        for (auto [j, x] : a[i]) dense[i][j] += x;
    auto p = dense_minimal_polynomial(dense);
    if (!expected_poly.empty()) assert(p == expected_poly);
    assert(sparse_matrix_minimal_polynomial(a, seed) == p);
    assert(sparse_matrix_determinant(a, seed) == matrix_determinant(dense));
}

int main() {
    check({}, 1, {1});
    check(SparseMatrix<mint>(1), 2, {0, 1});
    check({{{0, 7}}}, 3, {-7, 1});
    check(SparseMatrix<mint>(5), 4, {0, 1});
    check({{{1, 2}}, {{0, 3}}}, 5, {-6, 0, 1});
    check({{{1, 2}}, {{2, 3}}, {{0, 5}}}, 6, {-30, 0, 0, 1});
    check({{{0, 5}, {0, -5}, {1, 2}}, {{1, 0}}}, 7, {0, 0, 1});
    check({{{0, 3}, {1, 1}}, {{1, 3}}, {{2, 3}, {3, 1}}, {{3, 3}}}, 8, {9, -6, 1});
    check({{{0, 4}}, {{1, 4}}, {{2, 4}}}, 9, {-4, 1});

    mt19937 rng(568);
    for (int mask = 0; mask < (1 << 9); ++mask) {
        SparseMatrix<mint> a(3);
        for (int i = 0; i < 9; ++i)
            if ((mask >> i) & 1) a[i / 3].emplace_back(i % 3, 1);
        check(a, rng());
    }
    for (int n = 1; n <= 7; ++n) {
        for (int trial = 0; trial < 50; ++trial) {
            SparseMatrix<mint> a(n);
            int m = rng() % (n * n + 1);
            for (int k = 0; k < m; ++k) {
                int row = rng() % n, col = rng() % n;
                a[row].emplace_back(col, (int)(rng() % 11) - 5);
            }
            check(a, rng());
        }
    }
}
