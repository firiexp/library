#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_DETERMINANT_CPP

#include "../../fps/recurrence/berlekamp_massey.cpp"
#include "sparse_matrix.cpp"

namespace wiedemann_detail {
template<class T, class Index>
vector<T> project(const SparseMatrix<T>& a, const vector<T>& diagonal, mt19937_64& rng, int n, Index index) {
    uniform_int_distribution<unsigned> sample(0, T::get_mod() - 1);
    vector<T> u(n, T(0)), v(a.size(), T(0)), next(a.size(), T(0)), sequence(2 * n, T(0));
    for (auto& x : u) x = T(sample(rng));
    for (int i = 0; i < n; ++i) v[index(i).second] = T(sample(rng));
    for (int k = 0; k < 2 * n; ++k) {
        sequence[k] = dot<T>(n, [&](int i) { return pair{u[i], v[index(i).second]}; });
        if (k + 1 == 2 * n) break;
        for (int i = 0; i < n; ++i) {
            auto [r, c] = index(i);
            const auto& row = a[r];
            T sum = dot<T>(row.size(), [&](size_t j) { return pair{row[j].second, v[row[j].first]}; });
            next[c] = diagonal.empty() ? sum : diagonal[i] * sum;
        }
        v.swap(next);
    }
    auto p = berlekamp_massey(sequence);
    reverse(p.begin(), p.end());
    for (auto& x : p) x = -x;
    p.push_back(T(1));
    return p;
}

template<class T>
vector<T> projected_polynomial(const SparseMatrix<T>& a, const vector<T>& diagonal, mt19937_64& rng,
                               const vector<pair<int, int>>& remaining = {}) {
    if (remaining.empty()) {
        return project(a, diagonal, rng, a.size(), [](int i) { return pair{i, i}; });
    }
    return project(a, diagonal, rng, remaining.size(), [&](int i) { return remaining[i]; });
}

template<class T>
pair<T, int> peel(const SparseMatrix<T>& a, vector<pair<int, int>>& remaining) {
    int n = a.size();
    vector<size_t> degree(n);
    vector<int> owner(n);
    for (int i = 0; i < n; ++i) {
        bool nonzero = false;
        for (auto [j, x] : a[i]) {
            if (x == T(0)) continue;
            nonzero = true;
            ++degree[j];
            owner[j] ^= i;
        }
        if (!nonzero) return {T(0), 0};
    }
    vector<int> pivots;
    for (int j = 0; j < n; ++j) {
        if (!degree[j]) return {T(0), 0};
        if (degree[j] == 1) pivots.push_back(j);
    }
    if (pivots.empty()) return {T(1), n};
    vector<int> col(n, -1);
    T factor(1);
    for (int k = 0; k < (int)pivots.size(); ++k) {
        int pivot = pivots[k], i = owner[pivot];
        col[i] = pivot;
        for (auto [j, x] : a[i]) {
            if (x == T(0)) continue;
            owner[j] ^= i;
            --degree[j];
            if (j == pivot) factor *= x;
            else if (!degree[j]) return {T(0), 0};
            else if (degree[j] == 1) pivots.push_back(j);
        }
    }
    remaining.reserve(n - pivots.size());
    for (int i = 0, j = 0; i < n; ++i) {
        if (col[i] != -1) continue;
        while (!degree[j]) ++j;
        col[i] = j;
        remaining.emplace_back(i, j++);
    }
    for (int i = 0; i < n; ++i) {
        while (col[i] != i) {
            swap(col[i], col[col[i]]);
            factor = -factor;
        }
    }
    return {factor, (int)remaining.size()};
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
    vector<pair<int, int>> remaining;
    auto [factor, n] = wiedemann_detail::peel(a, remaining);
    if (!n) return factor;
    mt19937_64 rng(seed);
    uniform_int_distribution<unsigned> nonzero(1, T::get_mod() - 1);
    vector<T> diagonal(n, T(0));
    for (int trial = 0; trial < 8; ++trial) {
        T product(1);
        for (auto& x : diagonal) {
            x = T(nonzero(rng));
            product *= x;
        }
        auto p = wiedemann_detail::projected_polynomial(a, diagonal, rng, remaining);
        if (p[0] == T(0)) return T(0);
        if ((int)p.size() == n + 1) return factor * (n % 2 ? -p[0] : p[0]) / product;
    }
    return T(0);
}

#endif

/**
 * @brief 疎行列の行列式と最小多項式
 */
