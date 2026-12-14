#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_RANK_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_RANK_CPP

#include "gauss_jordan.cpp"

template<class T>
int matrix_rank(vector<vector<T>> A) {
    return elimination_detail::forward_eliminate<false, T>(A, nullptr);
}

#endif

/**
 * @brief 行列の階数
 */
