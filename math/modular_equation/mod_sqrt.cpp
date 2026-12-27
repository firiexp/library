#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_MOD_SQRT_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_EQUATION_MOD_SQRT_CPP

#include "../internal/montgomery.cpp"

namespace mod_sqrt_detail {
template<class U>
inline bool non_square(U a, U p) {
    bool negative = false;
    while (a > 1) {
        while (!(a & 1)) {
            if ((p & 7) == 3 || (p & 7) == 5) negative = !negative;
            a >>= 1;
        }
        if (a == 1) break;
        if ((a & p & 2) != 0) negative = !negative;
        U r = p % a;
        p = a;
        a = r;
    }
    return negative;
}

template<class U, bool lazy>
inline void prepare(const modular_detail::Montgomery<U, lazy> &c, U q, int s, U *roots) {
    U z = s == 2 ? 2 : 3;
    while (!non_square(z, c.mod)) z += 2;
    roots[s] = c.power(c.encode(z), q);
    for (int j = s; j > 1; --j) roots[j - 1] = c.mul(roots[j], roots[j]);
}

template<class U, bool lazy = false>
inline long long solve(U a, U p) {
    static thread_local modular_detail::Montgomery<U, lazy> c(p);
    static thread_local U roots[sizeof(U) * 8];
    if (p != c.mod) {
        c = modular_detail::Montgomery<U, lazy>(p);
        roots[1] = 0;
    }
    if ((p & 3) == 3) {
        U x = c.encode(a), r = c.power(x, p / 4 + 1);
        if (c.normalize(c.mul(r, r)) != c.normalize(x)) return -1;
        return c.decode(r);
    }
#if defined(__GNUC__) || defined(__clang__)
    int s = __builtin_ctzll(p - 1);
    U q = (p - 1) >> s;
#else
    U q = (p - 1) >> 2;
    int s = 2;
    while (!(q & 1)) {
        q >>= 1;
        ++s;
    }
#endif
    if (a == p - 1) {
        if (!roots[1]) prepare(c, q, s, roots);
        return c.decode(roots[2]);
    }
    a = c.encode(a);
    U t = c.power(a, q / 2);
    U r = c.mul(a, t);
    t = c.mul(t, r);
    int m = s;
    while (!c.is_one(t)) {
        U u = t;
        int i = 0;
        do {
            if (++i == m) return -1;
            u = c.mul(u, u);
        } while (!c.is_one(u));
        if (!roots[1]) prepare(c, q, s, roots);
        r = c.mul(r, roots[i + 1]);
        t = c.mul(t, roots[i]);
        m = i;
    }
    return c.decode(r);
}
}

inline long long mod_sqrt(long long a, long long p) {
    assert(p == 2 || (p > 2 && (p & 1)));
    if (a < 0 || a >= p) {
        a %= p;
        if (a < 0) a += p;
    }
    if (a <= 1) return a;
    if (p < (1LL << 30)) return mod_sqrt_detail::solve<unsigned, true>(a, p);
    if (p <= ~0U) return mod_sqrt_detail::solve(unsigned(a), unsigned(p));
    if (p < (1LL << 62)) return mod_sqrt_detail::solve<modular_detail::U64, true>(a, p);
    return mod_sqrt_detail::solve<modular_detail::U64>(a, p);
}

#endif

/**
 * @brief 平方根(mod p)
 */
