#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_MULTIPLICATIVE_ORDER_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_MULTIPLICATIVE_ORDER_CPP

#include "../modular/pow.cpp"
#include "../multiplicative/eulerphi.cpp"
#include "../prime/primefactor_ll.cpp"

inline ll multiplicative_order(ll x, ll m) {
    assert(m >= 1);
    if (m == 1) return 1;
    x %= m;
    if (x < 0) x += m;
    if (gcd(x, m) != 1) return -1;
    ll order = eulerphi_from_factors(prime_factor(m));
    for (ll p : prime_factor(order)) {
        if (pow_(x, order / p, m) == 1) order /= p;
    }
    return order;
}

#endif

/**
 * @brief 乗法位数(Multiplicative Order)
 */
