#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_POLYNOMIAL_INTERPOLATION_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_POLYNOMIAL_INTERPOLATION_CPP

#include "multipoint_evaluation.cpp"

inline poly polynomial_interpolation(const vector<mint> &xs, const vector<mint> &ys) {
    return MultipointEvaluator(xs).interpolate(ys);
}

#endif

/**
 * @brief 多項式補間(Polynomial Interpolation)
 */
