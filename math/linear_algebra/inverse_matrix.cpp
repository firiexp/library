#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP

#include "gauss_jordan.cpp"

template<class T>
inline vector<vector<T>> inverse_matrix(const vector<vector<T>> &A) {
    int n = A.size();
    auto B = A;
    vector<pair<int, int>> swaps;
    int rank = elimination_detail::reduce<true>(B, n, [&](int pivot, int col, T) {
        if (pivot != col) swaps.emplace_back(col, pivot);
        return nullptr;
    });
    if (rank != n) return {};
    reverse(swaps.begin(), swaps.end());
    for (auto &row : B)
        for (auto [i, j] : swaps) swap(row[i], row[j]);
    return B;
}

#endif

/**
 * @brief 逆行列(Inverse Matrix)
 */
