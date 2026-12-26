#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BERNOULLI_NUMBERS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BERNOULLI_NUMBERS_CPP

#include "../../fps/internal/poly.cpp"

inline vector<mint> bernoulli_numbers(int n) {
    assert(0 <= n && n / 2 < (1 << (NTT::max_base - 1)) && n + 1 < ntt_mod);
    int m = n / 2;
    if (n == 0) return {1};
    mint fact = 1;
    for (int i = 2; i <= 2 * m + 2; i += 2) fact *= mint(i - 1) * i;
    poly even(m + 1);
    even[m] = mint(2) / fact;
    for (int i = m; i > 0; --i) even[i - 1] = even[i] * (mint(2 * i + 1) * (2 * i + 2));
    even = even.inv();
    vector<mint> result(n + 1);
    result[0] = 1;
    result[1] = (ntt_mod - 1) / 2;
    fact = 1;
    for (int i = 2; i <= n; i += 2) {
        result[i] = -even[i / 2] * i * fact;
        fact *= mint(i - 1) * i;
    }
    return result;
}

#endif

/**
 * @brief ベルヌーイ数
 */
