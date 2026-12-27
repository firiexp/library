#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BELL_NUMBERS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BELL_NUMBERS_CPP

#include "../../fps/core/ntt.cpp"
#include "factorial.cpp"

inline vector<mint> bell_numbers(int n) {
    assert(0 <= n && n < (1 << 23));
    Factorial<> factorial(n);
    poly base(n + 1);
    for (int i = 1; i <= n; ++i) base[i] = factorial.inv_fact(i);
    poly result = base.exp();
    for (int i = 0; i <= n; ++i) result[i] *= factorial.fact(i);
    return move(result.v);
}

#endif

/**
 * @brief ベル数
 */
