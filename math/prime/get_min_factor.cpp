#ifndef FIRIEXP_LIBRARY_MATH_PRIME_GET_MIN_FACTOR_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_GET_MIN_FACTOR_CPP

#include "linear_sieve.cpp"

vector<int> get_min_factor(int n) {
    return LinearSieve(n, true).min_factor;
}

#endif

/**
 * @brief 最小素因数テーブル(Min Factor Table)
 */
