#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_TETRATION_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_TETRATION_CPP

#include "../multiplicative/eulerphi.cpp"
#include "../modular/pow.cpp"

inline ll totient(ll n) {
    return eulerphi(n);
}

namespace tetration_detail {
inline ull capped(ull a, ull n) {
    if (!n) return 1;
    if (a < 2) return a | (~n & 1);
    if (n == 1) return a;
    if (a >= 16 || n >= 5) return ~0ULL;
    if (n >= 3 && (a >= 4 || (a == 3 && n == 4))) return ~0ULL;
    ull x = a;
    while (--n) {
        ull e = x;
        x = 1;
        while (e--) x *= a;
    }
    return x;
}

inline ll phi(ll m) {
    struct Entry { ll m, value; };
    static thread_local Entry table[256]{};
    auto &e = table[ull(m) * 11400714819323198485ULL >> 56];
    if (e.m != m) e = {m, totient(m)};
    return e.value;
}

inline ull solve(ull a, ull n, ull m) {
    if (m == 1) return 0;
    ull exponent = capped(a, n - 1);
    if (exponent == ~0ULL) {
        ull next = phi(m);
        exponent = solve(a, n - 1, next) + next;
    }
    return pow_(a, exponent, m);
}
}

inline ll tetration(ll a, ll n, ll M) {
    assert(a >= 0 && n >= 0 && M >= 1);
    ull value = tetration_detail::capped(a, n);
    if (value < ull(M)) return value;
    return value == ~0ULL ? tetration_detail::solve(a, n, M) : value % M;
}

inline ull tetration(ll a, ll n, ll M, bool &large) {
    assert(a >= 0 && n >= 0 && M >= 1);
    ull value = tetration_detail::capped(a, n);
    large = value >= ull(M);
    if (!large) return value;
    return (value == ~0ULL ? tetration_detail::solve(a, n, M) : value % M) + M;
}

#endif

/**
 * @brief テトレーションの剰余
 */
