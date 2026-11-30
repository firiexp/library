#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP

#include "../../fps/recurrence/berlekamp_massey.cpp"
#include "../modular/modint.cpp"

using SparseMatrix = vector<vector<pair<int, mint>>>;

namespace wiedemann_detail {
vector<mint> projected_polynomial(const SparseMatrix& a, const vector<mint>& diagonal, mt19937_64& rng) {
    int n = a.size();
    uniform_int_distribution<unsigned> sample(0, mint::get_mod() - 1);
    vector<mint> u(n), v(n), next(n), sequence(2 * n);
    for (auto& x : u) x = sample(rng);
    for (auto& x : v) x = sample(rng);
    for (int k = 0; k < 2 * n; ++k) {
        mint dot = 0;
        for (int i = 0; i < n; ++i) dot += u[i] * v[i];
        sequence[k] = dot;
        if (k + 1 == 2 * n) break;
        for (int i = 0; i < n; ++i) {
            mint sum = 0;
            for (auto [j, value] : a[i]) sum += value * v[j];
            next[i] = diagonal.empty() ? sum : diagonal[i] * sum;
        }
        v.swap(next);
    }
    auto p = berlekamp_massey(sequence);
    reverse(p.begin(), p.end());
    for (auto& x : p) x = -x;
    p.push_back(1);
    return p;
}
}

vector<mint> sparse_matrix_minimal_polynomial(const SparseMatrix& a, uint64_t seed = random_device{}()) {
    mt19937_64 rng(seed);
    auto p = wiedemann_detail::projected_polynomial(a, {}, rng);
    if (p.size() == a.size() + 1) return p;
    auto q = wiedemann_detail::projected_polynomial(a, {}, rng);
    if (q.size() > p.size()) return q;
    return p;
}

mint sparse_matrix_determinant(const SparseMatrix& a, uint64_t seed = random_device{}()) {
    int n = a.size();
    if (n == 0) return 1;
    mt19937_64 rng(seed);
    uniform_int_distribution<unsigned> nonzero(1, mint::get_mod() - 1);
    vector<mint> diagonal(n);
    for (int trial = 0; trial < 8; ++trial) {
        mint product = 1;
        for (auto& x : diagonal) {
            x = nonzero(rng);
            product *= x;
        }
        auto p = wiedemann_detail::projected_polynomial(a, diagonal, rng);
        if (p[0] == mint(0)) return 0;
        if ((int)p.size() == n + 1) return (n % 2 ? -p[0] : p[0]) / product;
    }
    return 0;
}

#endif

/**
 * @brief 疎行列の行列式と最小多項式
 */
