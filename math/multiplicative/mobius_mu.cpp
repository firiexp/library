#ifndef FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MOBIUS_MU_CPP
#define FIRIEXP_LIBRARY_MATH_MULTIPLICATIVE_MOBIUS_MU_CPP

#include "../prime/primefactor_ll.cpp"

inline int mobius_mu(ll n) {
    assert(n >= 1);
    auto factors = prime_factor(n);
    if (adjacent_find(factors.begin(), factors.end()) != factors.end()) return 0;
    return factors.size() % 2 ? -1 : 1;
}

/**
 * @brief メビウス関数(単一値)
 */

#endif
