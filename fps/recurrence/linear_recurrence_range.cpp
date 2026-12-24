#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_RANGE_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_LINEAR_RECURRENCE_RANGE_CPP

#include "nth_term.cpp"
#include "fastkitamasa.cpp"

inline vector<mint> linear_recurrence_range(const vector<mint> &a, const vector<mint> &c, ll s, int m) {
    assert(!c.empty() && a.size() == c.size() && s >= 0 && m >= 0);
    assert(c.size() + m <= (1 << (NTT::max_base - 1)));
    if (m == 0) return {};
    int k = c.size();
    if (s <= k - m) return vector<mint>(a.begin() + s, a.begin() + s + m);
    poly q(k + 1);
    q[0] = 1;
    for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
    poly p(a);
    if (m == 1) {
        p *= q;
        return {nth_term(p.cut(k), q, s)};
    }
    auto extend = [&](poly &p, int size) {
        int need = size - k;
        constexpr auto max_term = 1ULL * (ntt_mod - 1) * (ntt_mod - 1);
        constexpr int block = min(32ULL, ~0ULL / max_term);
        if (min(k, need) <= 32 || 1LL * k * need <= 8192) {
            p.v.resize(size);
            for (int i = k; i < size; ++i) {
                for (int start = 0; start < k; start += block) {
                    unsigned long long sum = 0;
                    for (int j = start; j < min(start + block, k); ++j)
                        sum += 1ULL * c[j].val * p[i - j - 1].val;
                    p[i] += mint::raw(sum % ntt_mod);
                }
            }
        } else {
            p.v.resize(k + min(k, need));
            poly tail = middle_product(q, p);
            tail *= q.inv(need);
            p.v.resize(size);
            for (int i = 0; i < need; ++i) p[k + i] = -tail[i];
        }
    };
    if (s <= k) {
        extend(p, int(s) + m);
        return vector<mint>(p.v.begin() + s, p.v.end());
    }
    int count = m > 8 * k ? k : m;
    extend(p, k + count - 1);
    p = middle_product(FastKitamasa(q.rev()).kitamasa(s).rev(), p);
    if (count < m) extend(p, m);
    return std::move(p.v);
}

#endif

/**
 * @brief 線形漸化式の連続する項
 */
