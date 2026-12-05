#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SOLVE_LINEAR_SYSTEM_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SOLVE_LINEAR_SYSTEM_CPP

#include "gauss_jordan_mint.cpp"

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
    int rank = gauss_jordan(A, true);
    for (int row = rank; row < n; ++row) {
        if (A[row][m] != T(0)) return nullopt;
    }

    vector<int> pivot(rank), is_pivot(m);
    for (int row = 0; row < rank; ++row) {
        for (int col = 0; col < m; ++col) {
            if (A[row][col] != T(0)) {
                pivot[row] = col;
                is_pivot[col] = 1;
                break;
            }
        }
    }

    LinearSystemSolution<T> result{rank, vector<T>(m, T(0)), {}};
    for (int row = 0; row < rank; ++row) {
        result.particular[pivot[row]] = A[row][m];
    }
    if (!build_basis) return result;
    for (int col = 0; col < m; ++col) {
        if (is_pivot[col]) continue;
        vector<T> v(m, T(0));
        v[col] = T(1);
        for (int row = 0; row < rank; ++row) v[pivot[row]] = -A[row][col];
        result.basis.push_back(move(v));
    }
    return result;
}

#endif

/**
 * @brief 連立一次方程式の解空間
 */
