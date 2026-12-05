#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_INVERSE_MATRIX_CPP

template<class T>
vector<vector<T>> inverse_matrix(const vector<vector<T>> &A) {
    int n = A.size();
    auto B = A;
    vector<int> pivots(n);
    for (int col = 0; col < n; ++col) {
        int pivot = col;
        while (pivot < n && B[pivot][col] == T(0)) ++pivot;
        if (pivot == n) return {};
        pivots[col] = pivot;
        swap(B[pivot], B[col]);
        T inv = T(1) / B[col][col];
        B[col][col] = T(1);
        for (int j = 0; j < n; ++j) B[col][j] *= inv;
        for (int row = 0; row < n; ++row) {
            if (row != col && B[row][col] != T(0)) {
                T coeff = B[row][col];
                B[row][col] = T(0);
                for (int j = 0; j < n; ++j) {
                    B[row][j] -= B[col][j] * coeff;
                }
            }
        }
    }
    for (int col = n - 1; col >= 0; --col)
        if (pivots[col] != col)
            for (auto& row : B) swap(row[col], row[pivots[col]]);
    return B;
}

#endif

/**
 * @brief 逆行列(Inverse Matrix)
 */
