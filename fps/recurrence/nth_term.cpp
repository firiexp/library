#ifndef FIRIEXP_LIBRARY_FPS_RECURRENCE_NTH_TERM_CPP
#define FIRIEXP_LIBRARY_FPS_RECURRENCE_NTH_TERM_CPP

#include "../internal/poly.cpp"

namespace nth_term_detail {
inline mint coefficient(const poly& p, const poly& q, int n) {
    auto inverse = q.inv(n + 1);
    mint total = 0;
    for (int i = 0; i < min(p.size(), n + 1); ++i) total += p[i] * inverse[n - i];
    return total;
}

inline mint reduce(poly& p, poly& q, mint high_p, mint high_q, ll& n) {
    int k = p.size();
    assert(k >= 2 && !(k & (k - 1)) && q.size() == k);
    int h = __builtin_ctz(k);
    poly shifted_p(k), shifted_q(k);
    vector<mint> twist(k), reciprocal(k);
    twist[0] = reciprocal[0] = 1;
    for (int width = 1, level = 0; width < k; width <<= 1, ++level) {
        mint a = ntt.root_pow2(h + 1 - level);
        mint b = ntt.iroot_pow2(level + 2);
        for (int j = 0; j < width; ++j) {
            twist[width + j] = twist[j] * a;
            reciprocal[width + j] = reciprocal[j] * b;
        }
    }
    mint scale = ntt.inv_size(k);
    for (int i = 0; i < k; ++i) {
        shifted_p[i] = p[i] * twist[i];
        shifted_q[i] = q[i] * twist[i];
        twist[i] *= scale;
    }
    p[0] += high_p;
    q[0] += high_q;
    shifted_p[0] -= high_p;
    shifted_q[0] -= high_q;
    ntt.transform(p.v, 0);
    ntt.transform(q.v, 0);
    ntt.transform(shifted_p.v, 0);
    ntt.transform(shifted_q.v, 0);
    auto extend = [&](const poly& a, poly& shifted, mint high) {
        shifted.v = a.v;
        ntt.transform(shifted.v, 1);
        for (int i = 0; i < k; ++i) shifted[i] *= twist[i];
        shifted[0] -= high + high;
        ntt.transform(shifted.v, 0);
    };
    constexpr unsigned long long mod_squared = 1ULL * ntt_mod * ntt_mod;
    int steps = 0;
    while (true) {
        auto halve = [&](const poly& a, const poly& b, int base) {
            for (int i = 0; i < k / 2; ++i) {
                unsigned long long u = 1ULL * a[2 * i].val * b[2 * i + 1].val;
                unsigned long long v = 1ULL * a[2 * i + 1].val * b[2 * i].val;
                q[i + base] = b[2 * i] * b[2 * i + 1];
                if (n & 1) {
                    p[i + base] = mint::raw((u + mod_squared - v) % ntt_mod) * reciprocal[i + base];
                } else {
                    p[i + base] = mint::raw((u + v) % ntt_mod);
                }
            }
        };
        halve(p, q, 0);
        halve(shifted_p, shifted_q, k / 2);
        high_p = n & 1 ? mint(0) : (high_p + high_p) * high_q;
        high_q *= high_q;
        n >>= 1;
        ++steps;
        if (n < k / 2) break;
        extend(p, shifted_p, high_p);
        extend(q, shifted_q, high_q);
    }
    ntt.transform(p.v, 1);
    ntt.transform(q.v, 1);
    p[0] -= high_p * mint(k);
    q[0] -= high_q * mint(k);
    return mint((ntt_mod + 1) / 2).pow(steps);
}
}

inline mint nth_term(const poly& p_input, const poly& q_input, ll n) {
    assert(n >= 0 && q_input.size() > 0 && q_input[0] != mint(0));
    if (p_input.size() == 0) return 0;
    if (q_input.size() == 1) return n < p_input.size() ? p_input[n] / q_input[0] : mint(0);
    if (n == 0) return p_input[0] / q_input[0];
    int ps = n < p_input.size() ? int(n) + 1 : p_input.size();
    int qs = n < q_input.size() ? int(n) + 1 : q_input.size();
    while (ps && p_input[ps - 1] == mint(0)) --ps;
    while (qs > 1 && q_input[qs - 1] == mint(0)) --qs;
    if (!ps) return 0;
    if (qs == 1) return n < ps ? p_input[n] / q_input[0] : mint(0);
    int d = qs - 1;
    int first = 1;
    while (first < d && q_input[first] == mint(0)) ++first;
    if (first == d) {
        int residue = n % d;
        if (residue >= ps) return 0;
        mint inv = q_input[0].inv(), ratio = -q_input[d] * inv;
        mint value = 0;
        for (int i = residue; i < ps; i += d) value = value * ratio + p_input[i];
        return value * ratio.pow(n / d - (ps - 1 - residue) / d) * inv;
    }
    assert(max(ps, qs) <= (1 << (NTT::max_base - 1)));
    int k = 2;
    while (k < max(ps, qs) - 1) k <<= 1;
    if (n < k) return nth_term_detail::coefficient(p_input, q_input, int(n));
    poly p(k), q(k);
    copy_n(p_input.v.begin(), min(ps, k), p.v.begin());
    copy_n(q_input.v.begin(), min(qs, k), q.v.begin());
    mint high_p = ps > k ? p_input[k] : mint(0);
    mint high_q = qs > k ? q_input[k] : mint(0);
    mint scale = nth_term_detail::reduce(p, q, high_p, high_q, n);
    return scale * nth_term_detail::coefficient(p, q, int(n));
}

#endif

/**
 * @brief 有理型母関数のN項目
 */
