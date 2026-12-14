#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_CPP

#include "gauss_jordan.cpp"

template<class T>
T matrix_determinant(vector<vector<T>> A) {
    T det(1);
    int rank = elimination_detail::forward_eliminate<true>(A, &det);
    return rank == (int)A.size() ? det : T(0);
}

#endif

/**
 * @brief 行列式(Matrix Determinant)
 */
