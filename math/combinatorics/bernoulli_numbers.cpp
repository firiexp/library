#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BERNOULLI_NUMBERS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BERNOULLI_NUMBERS_CPP

#include "../../fps/core/ntt.cpp"
#include "factorial.cpp"

vector<mint> bernoulli_numbers(int n) {
    assert(0 <= n && n < (1 << 23));
    Factorial<> factorial(n + 1);
    poly base(n + 1);
    for (int i = 0; i <= n; ++i) base[i] = factorial.inv_fact(i + 1);
    poly result = base.inv();
    for (int i = 0; i <= n; ++i) result[i] *= factorial.fact(i);
    return move(result.v);
}

#endif

/**
 * @brief ベルヌーイ数
 */
