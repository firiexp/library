#ifndef FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_CPP
#define FIRIEXP_LIBRARY_MATH_PRIME_GET_PRIME_CPP

#include "get_prime_wheel.cpp"

inline vector<int> get_prime(int n) {
    return PrimeWheelSieve(n).primes;
}

#endif

/**
 * @brief 素数列挙
 */
