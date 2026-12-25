#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_CPP

#include "nth_term.cpp"
#include "berlekamp_massey.cpp"

inline mint linear_recurrence(const vector<mint> &a, const vector<mint> &c, ll n) {
    assert(n >= 0);
    if (n < (ll)a.size()) return a[(int)n];
    int k = (int)c.size();
    if (k == 0) return mint(0);
    poly q(k + 1);
    q[0] = 1;
    for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
    poly p(k);
    copy_n(a.begin(), min(k, (int)a.size()), p.v.begin());
    p *= q;
    return nth_term(p.cut(k), q, n);
}

inline mint linear_recurrence(const vector<mint> &a, ll n) {
    assert(n >= 0);
    if (n < (ll)a.size()) return a[(int)n];
    return linear_recurrence(a, berlekamp_massey(a), n);
}

#endif

/**
 * @brief 線形漸化式(Linear Recurrence)
 */
