#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SOLVE_LINEAR_SYSTEM_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SOLVE_LINEAR_SYSTEM_CPP

#include "gauss_jordan.cpp"

template<class T>
struct LinearSystemSolution {
    int rank;
    vector<T> particular;
    vector<vector<T>> basis;
};

template<class T>
optional<LinearSystemSolution<T>> solve_linear_system(
    vector<vector<T>> A, const vector<T>& b, int variables = -1, bool build_basis = true) {
    int n = A.size();
    assert(variables >= -1 && (int)b.size() == n);
    int m = variables < 0 ? (n ? (int)A[0].size() : 0) : variables;
    for (int row = 0; row < n; ++row) {
        assert((int)A[row].size() == m);
        A[row].push_back(b[row]);
    }
    vector<int> pivot;
    int rank = elimination_detail::reduce(A, m, [&](int, int col, T) -> T* {
        pivot.push_back(col);
        return nullptr;
    });
    for (int row = rank; row < n; ++row) {
        if (A[row][m] != T(0)) return nullopt;
    }

    LinearSystemSolution<T> result{rank, vector<T>(m, T(0)), {}};
    for (int row = 0; row < rank; ++row) {
        result.particular[pivot[row]] = A[row][m];
    }
    if (build_basis) result.basis = elimination_detail::kernel_basis(A, m, pivot);
    return result;
}

#endif

/**
 * @brief 連立一次方程式の解空間
 */
