#ifndef FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP

#include "../internal/poly.cpp"

namespace ntt_detail {
inline bool mod_sqrt(mint a, mint &x) {
    if (!a.val) {
        x = 0;
        return true;
    }
    int m = NTT::max_base;
    mint t = a.pow(((ntt_mod - 1) >> m) / 2);
    mint r = a * t;
    t *= r;
    while (t != mint(1)) {
        mint u = t;
        int i = 0;
        do {
            if (++i == m) return false;
            u *= u;
        } while (u != mint(1));
        r *= ntt.root_pow2(i + 1);
        t *= ntt.root_pow2(i);
        m = i;
    }
    x = r;
    return true;
}
}

inline poly poly::log(int deg) const {
    assert(!v.empty() && v[0] == mint(1));
    deg = precision(deg);
    if (deg == 0) return poly();
    poly derivative(min(size(), deg) - 1);
    for (int i = 1; i <= derivative.size(); ++i) derivative[i - 1] = v[i] * mint(i);
    derivative *= inv(deg - 1);
    derivative.v.resize(deg - 1);
    return derivative.integral();
}

namespace firiexp_fps {
inline void extend_inverse(poly &c, const vector<mint> &f, const vector<mint> &g, vector<mint> &z) {
    int m = g.size();
    z.resize(m);
    for (int i = 0; i < m; ++i) z[i] = f[i] * g[i];
    ntt.transform(z, 1);
    fill(z.begin(), z.begin() + m / 2, mint(0));
    ntt.transform(z, 0);
    for (int i = 0; i < m; ++i) z[i] *= g[i];
    ntt.transform(z, 1);
    mint scale = ntt_inv_size(m);
    scale *= -scale;
    c.v.resize(m);
    for (int i = m / 2; i < m; ++i) c[i] = z[i] * scale;
}
}

inline poly poly::exp(int deg) const {
    assert(v.empty() || v[0] == mint(0));
    deg = precision(deg);
    if (deg == 0) return poly();
    poly b;
    if (sparse<Exponential>(b, deg)) return b;
    b.v.reserve(deg);
    sparse<Exponential>(b, seed_size);
    const mint *invs = reciprocals(deg - 1);
    poly c = b.inv(seed_size / 2), inverse_ntt = c.pre(seed_size);
    ntt.transform(inverse_ntt.v, 0);
    c.v.reserve(deg);
    for (int m = seed_size; m < deg; m <<= 1) {
        int rest = deg - m;
        bool partial = rest <= m / 2;
        poly y = b.pre(partial ? m : 2 * m);
        ntt.transform(y.v, 0);
        poly x(m);
        if (!partial) firiexp_fps::extend_inverse(c, y.v, inverse_ntt.v, x.v);
        int d = min(m, size()) - 1;
        for (int i = 0; i < d; ++i) x[i] = v[i + 1] * mint(i + 1);
        fill(x.v.begin() + d, x.v.end(), mint(0));
        ntt.transform(x.v, 0);
        for (int i = 0; i < m; ++i) x[i] *= y[i];
        ntt_ifft(x.v);
        for (int i = 0; i + 1 < m; ++i) x[i] -= b[i + 1] * mint(i + 1);
        if (partial) {
            poly correction(rest);
            correction[0] = x[m - 1];
            for (int i = 1; i < rest; ++i) correction[i] = x[i - 1];
            correction *= c.pre(rest);
            correction.v.resize(rest);
            for (int i = 0; i < rest; ++i) {
                correction[i] *= invs[m + i];
                if (m + i < size()) correction[i] += v[m + i];
            }
            correction *= b.pre(rest);
            b.v.insert(b.v.end(), correction.v.begin(), correction.v.begin() + rest);
            return b;
        }
        inverse_ntt = c.pre(2 * m);
        ntt.transform(inverse_ntt.v, 0);

        x.v.resize(2 * m);
        for (int i = 0; i + 1 < m; ++i) {
            x[m + i] = x[i];
            x[i] = mint(0);
        }
        ntt.transform(x.v, 0);
        for (int i = 0; i < 2 * m; ++i) x[i] *= inverse_ntt[i];
        ntt_ifft(x.v);
        for (int i = min(deg, 2 * m) - 1; i >= m; --i) x[i] = x[i - 1] * invs[i];
        for (int i = m; i < min(size(), 2 * m); ++i) x[i] += v[i];
        fill(x.v.begin(), x.v.begin() + m, mint(0));
        ntt.transform(x.v, 0);
        for (int i = 0; i < 2 * m; ++i) x[i] *= y[i];
        ntt_ifft(x.v);
        b.v.insert(b.v.end(), x.v.begin() + m, x.v.begin() + min(2 * m, deg));
    }
    return b;
}

inline poly poly::pow(long long k, int deg) const {
    assert(k >= 0);
    deg = precision(deg);
    if (deg == 0) return poly();
    if (k == 1) return pre(deg);
    poly ret(deg);
    if (k == 0) {
        ret[0] = 1;
        return ret;
    }
    int lead = 0;
    while (lead < min(size(), deg) && v[lead] == mint(0)) lead++;
    if (lead == min(size(), deg)) return ret;
    if (lead > 0 && k > (deg - 1) / lead) return ret;
    int shift = lead * k;
    int rem_deg = deg - shift;
    int end = lead + min(size() - lead, rem_deg);
    if (k <= 64) while (v[end - 1].val == 0) --end;
    if (k > 64 || (end - lead > 256 && (end - lead) * k >= rem_deg)) {
        if (sparse<Power>(ret, rem_deg, lead, k)) return ret;
    }
    if (k <= 64) {
        poly base(vector<mint>(v.begin() + lead, v.begin() + end));
        poly ans(1);
        ans[0] = 1;
        while (k) {
            if (k & 1) (ans *= base).cut(rem_deg);
            k >>= 1;
            if (!k) break;
            (base *= base).cut(rem_deg);
        }
        copy(ans.v.begin(), ans.v.end(), ret.v.begin() + shift);
        return ret;
    }
    poly f(end - lead);
    mint inv_lead = v[lead].inv();
    for (int i = 0; i < f.size(); ++i) f[i] = v[i + lead] * inv_lead;
    poly g = f.log(rem_deg);
    g *= mint(k);
    g = g.exp(rem_deg);
    mint coeff = v[lead].pow(k);
    for (int i = 0; i < g.size(); ++i) ret[i + shift] = g[i] * coeff;
    return ret;
}

inline poly poly::sqrt(int deg) const {
    deg = precision(deg);
    poly ret(deg);
    if (deg == 0) return ret;
    int lead = 0;
    while (lead < size() && v[lead] == mint(0)) lead++;
    if (lead == size()) return ret;
    if (lead & 1) return poly();
    mint sq0;
    if (!ntt_detail::mod_sqrt(v[lead], sq0)) return poly();
    int shift = lead >> 1;
    if (shift >= deg) return ret;
    int rem_deg = deg - shift;
    int terms = min(size() - lead, rem_deg);
    while (terms > 1 && v[lead + terms - 1] == mint(0)) --terms;
    auto root = ret.v.begin() + shift;
    root[0] = sq0;
    if (terms == 1) return ret;

    int seed = min(seed_size, rem_deg);
    mint inv_twice_root = (sq0 + sq0).inv();
    for (int i = 1; i < seed; ++i) {
        mint error = i < terms ? v[lead + i] : mint(0);
        if (i > 1) error -= dot(&root[1], &root[i - 1], i - 1);
        root[i] = error * inv_twice_root;
    }
    if (seed == rem_deg) return ret;

    poly inverse = poly(vector<mint>(root, root + seed)).inv(seed);
    vector<mint> inverse_ntt, square, error;
    mint minus_half = -mint(2).inv();
    for (int k = seed; k < rem_deg; k <<= 1) {
        square.resize(k);
        copy_n(root, k, square.begin());
        ntt.transform(square, 0);
        int rest = rem_deg - k;
        bool partial = rest <= k / 2;
        if (!partial && k > seed) firiexp_fps::extend_inverse(inverse, square, inverse_ntt, error);
        for (auto &x : square) x *= x;
        ntt_ifft(square);
        for (int i = 0; i < min(k, terms); ++i) square[i] -= v[lead + i];
        for (int i = k; i < min(2 * k, terms); ++i) square[i - k] -= v[lead + i];
        if (partial) {
            square.resize(rest);
            poly correction(std::move(square));
            correction *= inverse.pre(rest);
            for (int i = 0; i < rest; ++i) root[k + i] = correction[i] * minus_half;
            return ret;
        }
        inverse_ntt = inverse.v;
        inverse_ntt.resize(2 * k);
        ntt.transform(inverse_ntt, 0);
        square.resize(2 * k);
        ntt.transform(square, 0);
        for (int i = 0; i < 2 * k; ++i) square[i] *= inverse_ntt[i];
        ntt_ifft(square);
        for (int i = k; i < min(2 * k, rem_deg); ++i) root[i] = square[i - k] * minus_half;
    }
    return ret;
}

/**
 * @brief NTT・形式的冪級数(NTT/FPS)
 */

#endif
