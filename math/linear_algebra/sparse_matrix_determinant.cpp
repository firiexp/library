#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP

#include "../../fps/recurrence/berlekamp_massey.cpp"

template<class T>
using SparseMatrix = vector<vector<pair<int, T>>>;

namespace wiedemann_detail {
template<class T>
vector<T> projected_polynomial(const SparseMatrix<T>& a, const vector<T>& diagonal, mt19937_64& rng) {
    int n = a.size();
    uniform_int_distribution<unsigned> sample(0, T::get_mod() - 1);
    vector<T> u(n, T(0)), v(n, T(0)), next(n, T(0)), sequence(2 * n, T(0));
    for (auto& x : u) x = T(sample(rng));
    for (auto& x : v) x = T(sample(rng));
    for (int k = 0; k < 2 * n; ++k) {
        T dot(0);
        for (int i = 0; i < n; ++i) dot += u[i] * v[i];
        sequence[k] = dot;
        if (k + 1 == 2 * n) break;
        for (int i = 0; i < n; ++i) {
            T sum(0);
            for (auto [j, value] : a[i]) sum += value * v[j];
            next[i] = diagonal.empty() ? sum : diagonal[i] * sum;
        }
        v.swap(next);
    }
    auto p = berlekamp_massey(sequence);
    reverse(p.begin(), p.end());
    for (auto& x : p) x = -x;
    p.push_back(T(1));
    return p;
}
}

template<class T>
vector<T> sparse_matrix_minimal_polynomial(const SparseMatrix<T>& a, uint64_t seed = random_device{}()) {
    mt19937_64 rng(seed);
    auto p = wiedemann_detail::projected_polynomial(a, {}, rng);
    if (p.size() == a.size() + 1) return p;
    auto q = wiedemann_detail::projected_polynomial(a, {}, rng);
    if (q.size() > p.size()) return q;
    return p;
}

template<class T>
T sparse_matrix_determinant(const SparseMatrix<T>& a, uint64_t seed = random_device{}()) {
    int n = a.size();
    if (n == 0) return T(1);
    mt19937_64 rng(seed);
    uniform_int_distribution<unsigned> nonzero(1, T::get_mod() - 1);
    vector<T> diagonal(n, T(0));
    for (int trial = 0; trial < 8; ++trial) {
        T product(1);
        for (auto& x : diagonal) {
            x = T(nonzero(rng));
            product *= x;
        }
        auto p = wiedemann_detail::projected_polynomial(a, diagonal, rng);
        if (p[0] == T(0)) return T(0);
        if ((int)p.size() == n + 1) return (n % 2 ? -p[0] : p[0]) / product;
    }
    return T(0);
}

#endif

/**
 * @brief 疎行列の行列式と最小多項式
 */
