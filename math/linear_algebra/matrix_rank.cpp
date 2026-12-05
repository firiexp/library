#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_RANK_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_RANK_CPP

template<class T>
int matrix_rank(vector<vector<T>> A) {
    int h = A.size(), w = h ? A[0].size() : 0;
    int rank = 0;
    for (int col = 0; col < w && rank < h; ++col) {
        int pivot = rank;
        while (pivot < h && A[pivot][col] == T(0)) ++pivot;
        if (pivot == h) continue;
        swap(A[pivot], A[rank]);
        T inv = T(1) / A[rank][col];
        for (int row = rank + 1; row < h; ++row) {
            if (A[row][col] == T(0)) continue;
            T factor = A[row][col] * inv;
            for (int j = col + 1; j < w; ++j) A[row][j] -= A[rank][j] * factor;
        }
        ++rank;
    }
    return rank;
}

#endif

/**
 * @brief 行列の階数
 */
