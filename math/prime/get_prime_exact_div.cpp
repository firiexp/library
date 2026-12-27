#ifndef FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_EXACT_DIV_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_EXACT_DIV_CPP

#include "exact_div.cpp"
#include "linear_sieve.cpp"

inline vector<ExactDiv<uint>> get_prime_exact_div(int n) {
    vector<ExactDiv<uint>> res;
    auto primes = LinearSieve(n).primes;
    res.reserve(primes.size());
    for (auto &&p : primes) res.emplace_back((uint)p);
    return res;
}

#endif

/**
 * @brief 素数列挙(ExactDiv)
 */
