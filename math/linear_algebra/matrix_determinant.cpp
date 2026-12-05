#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_CPP

template<class T>
T matrix_determinant(vector<vector<T>> A) {
    int n = A.size();
    T det(1);
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        while (pivot < n && A[pivot][col] == T(0)) ++pivot;
        if (pivot == n) return T(0);
        if (pivot != col) {
            swap(A[pivot], A[col]);
            det = -det;
        }
        det *= A[col][col];
        T inv = T(1) / A[col][col];
        for (int row = col + 1; row < n; ++row) {
            if (A[row][col] == T(0)) continue;
            T coeff = A[row][col] * inv;
            for (int j = col; j < n; ++j) {
                A[row][j] -= A[col][j] * coeff;
            }
        }
    }
    return det;
}

#endif

/**
 * @brief 行列式(Matrix Determinant)
 */
