#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_CPP

#include "nth_term.cpp"
#include "fastkitamasa.cpp"
#include "berlekamp_massey.cpp"

mint linear_recurrence(const vector<mint> &a, const vector<mint> &c, ll n) {
    if (n < (ll)a.size()) return a[(int)n];
    int k = (int)c.size();
    if (k == 0) return mint(0);
    poly q(k + 1);
    q[0] = 1;
    for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
    vector<mint> aa(k, mint(0));
    for (int i = 0; i < min(k, (int)a.size()); ++i) aa[i] = a[i];
    poly p = (poly(aa) * q).cut(k);
    return nth_term(p, q, n);
}

mint linear_recurrence(const vector<mint> &a, ll n) {
    if (n < (ll)a.size()) return a[(int)n];
    return linear_recurrence(a, berlekamp_massey(a), n);
}

vector<mint> linear_recurrence_range(const vector<mint> &a, const vector<mint> &c, ll s, int m) {
    assert(!c.empty() && a.size() == c.size() && s >= 0 && m >= 0);
    assert(c.size() + m <= (1 << 22));
    if (m == 0) return {};
    int k = c.size();
    if (s <= k - m) return vector<mint>(a.begin() + s, a.begin() + s + m);
    if (m == 1) return {linear_recurrence(a, c, s)};
    poly q(k + 1);
    q[0] = 1;
    for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
    poly r = FastKitamasa(q.rev()).kitamasa(s);
    int length = k + m - 1;
    poly p = (poly(a) * q).cut(k);
    poly prefix = (p * q.inv(length)).cut(length);
    return middle_product(r.rev(), prefix).v;
}

#endif

/**
 * @brief 線形漸化式(Linear Recurrence)
 */
