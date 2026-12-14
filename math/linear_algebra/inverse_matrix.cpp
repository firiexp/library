#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP

#include "gauss_jordan.cpp"

template<class T>
vector<vector<T>> inverse_matrix(const vector<vector<T>> &A) {
    int n = A.size();
    auto B = A;
    vector<int> pivots(n);
    int rank = elimination_detail::reduce<true>(B, n, [&](int pivot, int col, T) -> T* {
        pivots[col] = pivot;
        return nullptr;
    });
    if (rank != n) return {};
    for (int col = n - 1; col >= 0; --col)
        if (pivots[col] != col)
            for (auto& row : B) swap(row[col], row[pivots[col]]);
    return B;
}

#endif

/**
 * @brief 逆行列(Inverse Matrix)
 */
