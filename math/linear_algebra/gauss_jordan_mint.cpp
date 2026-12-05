#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_MINT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_GAUSS_JORDAN_MINT_CPP

template<class T>
int gauss_jordan(vector<vector<T>> &A, bool is_extended = false) {
    if (A.empty()) return 0;
    int m = A.size(), n = A[0].size();
    int rank = 0;
    for (int col = 0; col < n; ++col) {
        if (is_extended && col == n-1) break;
        int pivot = -1;
        for (int row = rank; row < m; ++row) {
            if (A[row][col] != T(0)) {
                pivot = row;
                break;
            }
        }
        if (pivot == -1) continue;
        swap(A[pivot], A[rank]);
        T d = T(1) / A[rank][col];
        for (int col2 = col; col2 < n; ++col2) A[rank][col2] *= d;
        for (int row = 0; row < m; ++row) {
            if (row != rank && A[row][col] != T(0)) {
                auto fac = A[row][col];
                for (int col2 = col; col2 < n; ++col2) {
                    A[row][col2] -= A[rank][col2] * fac;
                }
            }
        }
        ++rank;
    }
    return rank;
}

#endif

/**
 * @brief Gauss-Jordan消去(modint)
 */
