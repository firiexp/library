#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_COLUMN_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_COLUMN_CPP

#include "../../fps/core/ntt.cpp"
#include "factorial.cpp"

inline vector<mint> stirling_first_column(int n, int k) {
    assert(0 <= n && n < (1 << 22) && k >= 0);
    vector<mint> result(n + 1);
    if (k == 0) result[0] = 1;
    if (k == 0 || k > n) return result;
    Factorial<> factorial(n);
    poly base(n - k + 1);
    for (int i = 0; i <= n - k; ++i) {
        mint inverse = factorial.inv(i + 1);
        base[i] = i % 2 ? -inverse : inverse;
    }
    poly exponent = base.log();
    exponent *= mint(k);
    poly column = exponent.exp();
    column *= factorial.inv_fact(k);
    for (int i = k; i <= n; ++i) result[i] = column[i - k] * factorial.fact(i);
    return result;
}

#endif

/**
 * @brief 符号付き第一種Stirling数(k固定)
 */
