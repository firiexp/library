#ifndef FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP

#include "../internal/poly.cpp"

bool mod_sqrt(mint a, mint &x) {
    if (a == mint(0)) {
        x = mint(0);
        return true;
    }
    if (a.pow((ntt_mod - 1) >> 1) != mint(1)) return false;
    if (ntt_mod % 4 == 3) {
        x = a.pow((ntt_mod + 1) >> 2);
        return true;
    }
    constexpr int s = __builtin_ctz(ntt_mod - 1);
    constexpr int q = (ntt_mod - 1) >> s;
    static const mint initial_c = []() {
        mint z = 2;
        while (z.pow((ntt_mod - 1) >> 1) == mint(1)) ++z;
        return z.pow(q);
    }();
    mint c = initial_c;
    mint t = a.pow(q);
    mint r = a.pow((q + 1) >> 1);
    int m = s;
    while (t != mint(1)) {
        int i = 1;
        mint tt = t * t;
        while (i < m && tt != mint(1)) {
            tt *= tt;
            ++i;
        }
        mint b = c.pow(1LL << (m - i - 1));
        r *= b;
        c = b * b;
        t *= c;
        m = i;
    }
    x = r;
    return true;
}

inline poly poly::log(int deg) const {
    assert(!v.empty() && v[0] == mint(1));
    if (deg == -1) deg = (int)this->size();
    if (deg == 0) return poly();
    poly derivative(min(size(), deg) - 1);
    for (int i = 1; i <= derivative.size(); ++i) derivative[i - 1] = v[i] * mint(i);
    derivative *= inv(deg - 1);
    derivative.v.resize(deg - 1);
    return derivative.integral();
}

inline poly poly::exp(int deg) const {
    assert(v.size() == 0 || v[0] == mint(0));
    if (deg == -1) deg = v.size();
    if (deg == 0) return poly();
    static vector<mint> invs = {mint(0), mint(1)};
    auto ensure_invs = [&](int n) {
        if ((int)invs.size() <= n) {
            int old = (int)invs.size();
            invs.resize(n + 1);
            for (int i = old; i <= n; ++i) invs[i] = mint(ntt_mod - ntt_mod / i) * invs[ntt_mod % i];
        }
    };
    pair<int, mint> terms[32];
    int count = 0;
    for (int i = 1; i < min(size(), deg); ++i) if (v[i] != mint(0)) {
        if (count == 32) {
            ++count;
            break;
        }
        terms[count++] = {i, mint(i) * v[i]};
    }
    if (count <= 32) {
        poly res(deg);
        res[0] = 1;
        if (count == 0) return res;
        ensure_invs(deg - 1);
        for (int i = 1; i < deg; ++i) {
            unsigned long long sum = 0;
            for (int first = 0; first < count && terms[first].first <= i; first += 16) {
                for (int j = first; j < min(first + 16, count) && terms[j].first <= i; ++j) {
                    sum += (unsigned long long)terms[j].second.val * res[i - terms[j].first].val;
                }
                sum %= ntt_mod;
            }
            res[i] = mint::raw(sum) * invs[i];
        }
        return res;
    }
    poly b(vector<mint>{mint(1), (1 < size() ? v[1] : mint(0))});
    poly c(vector<mint>{mint(1)}), inverse_ntt(vector<mint>{mint(1), mint(1)});
    b.v.reserve(deg);
    c.v.reserve(deg);
    for (int m = 2; m < deg; m <<= 1) {
        int rest = deg - m;
        bool partial = rest <= m / 2;
        poly y = b.pre(partial ? m : 2 * m);
        ntt.transform(y.v, 0);
        poly x(m);
        for (int i = 0; i + 1 < m && i + 1 < size(); ++i) x[i] = v[i + 1] * mint(i + 1);
        x[m - 1] = mint(0);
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
            ensure_invs(deg - 1);
            for (int i = 0; i < rest; ++i) {
                correction[i] *= invs[m + i];
                if (m + i < size()) correction[i] += v[m + i];
            }
            correction *= b.pre(rest);
            b.v.insert(b.v.end(), correction.v.begin(), correction.v.begin() + rest);
            return b;
        }
        poly z(m);
        for (int i = 0; i < m; ++i) z[i] = y[i] * inverse_ntt[i];
        ntt_ifft(z.v);
        fill(z.v.begin(), z.v.begin() + m / 2, mint(0));
        ntt.transform(z.v, 0);
        for (int i = 0; i < m; ++i) z[i] *= -inverse_ntt[i];
        ntt_ifft(z.v);
        c.v.insert(c.v.end(), z.v.begin() + m / 2, z.v.end());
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
        ensure_invs(2 * m - 1);
        for (int i = 2 * m - 1; i >= m; --i) x[i] = x[i - 1] * invs[i];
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
    if (deg == -1) deg = size();
    if (deg <= 0) return poly();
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
    int shift = static_cast<int>(1LL * lead * k);
    int rem_deg = deg - shift;
    if (0 < k && k <= 64) {
        int end = lead + min(size() - lead, rem_deg);
        while (end > lead && v[end - 1] == mint(0)) end--;
        poly base(vector<mint>(v.begin() + lead, v.begin() + end));
        poly ans(1);
        ans[0] = 1;
        long long e = k;
        while (e > 0) {
            if (e & 1) {
                ans *= base;
                if (ans.size() > rem_deg) ans.v.resize(rem_deg);
            }
            e >>= 1;
            if (e == 0) break;
            base *= base;
            if (base.size() > rem_deg) base.v.resize(rem_deg);
        }
        for (int i = 0; i < ans.size(); ++i) ret[i + shift] = ans[i];
        return ret;
    }
    struct Term { int degree; mint value, weight; };
    Term terms[16];
    int count = 0;
    for (int i = 1; i < min(size() - lead, rem_deg); ++i) if (v[lead + i] != mint(0)) {
        if (count == 16) {
            ++count;
            break;
        }
        terms[count++] = {i, v[lead + i], mint(0)};
    }
    if (count <= 16) {
        ret[shift] = v[lead].pow(k);
        if (count == 0) return ret;
        mint inverse = v[lead].inv(), exponent(k);
        for (int j = 0; j < count; ++j) {
            terms[j].value *= inverse;
            terms[j].weight = (exponent * mint(terms[j].degree) + mint(1)) * terms[j].value;
        }
        static vector<mint> invs = {mint(0), mint(1)};
        if ((int)invs.size() < rem_deg) {
            int old = invs.size();
            invs.resize(rem_deg);
            for (int i = old; i < rem_deg; ++i) invs[i] = mint(ntt_mod - ntt_mod / i) * invs[ntt_mod % i];
        }
        for (int i = 1; i < rem_deg; ++i) {
            unsigned long long sum = 0;
            for (int j = 0; j < count && terms[j].degree <= i; ++j) {
                terms[j].weight -= terms[j].value;
                sum += (unsigned long long)terms[j].weight.val * ret[shift + i - terms[j].degree].val;
            }
            ret[shift + i] = mint::raw(sum % ntt_mod) * invs[i];
        }
        return ret;
    }
    poly f(min(size() - lead, rem_deg));
    mint inv_lead = v[lead].inv();
    for (int i = 0; i < f.size(); ++i) f[i] = v[i + lead] * inv_lead;
    poly g = f.log(rem_deg);
    mint k_mint = mint(k);
    g *= k_mint;
    g = g.exp(rem_deg);
    mint coeff = v[lead].pow(k);
    for (int i = 0; i < g.size(); ++i) ret[i + shift] = g[i] * coeff;
    return ret;
}

inline poly poly::sqrt(int deg) const {
    if (deg == -1) deg = size();
    poly ret(max(0, deg));
    if (deg <= 0) return ret;
    int lead = 0;
    while (lead < size() && v[lead] == mint(0)) lead++;
    if (lead == size()) return ret;
    if (lead & 1) return poly();
    mint sq0;
    if (!mod_sqrt(v[lead], sq0)) return poly();
    int shift = lead >> 1;
    if (shift >= deg) return ret;
    int rem_deg = deg - shift;
    int terms = min(size() - lead, rem_deg);
    while (terms > 1 && v[lead + terms - 1] == mint(0)) --terms;
    auto root = ret.v.begin() + shift;
    root[0] = sq0;
    if (terms == 1) return ret;

    int seed = min(32, rem_deg);
    mint inv_twice_root = (sq0 + sq0).inv();
    for (int i = 1; i < seed; ++i) {
        mint error = i < terms ? v[lead + i] : mint(0);
        for (int j = 1; j < i; ++j) error -= root[j] * root[i - j];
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
        if (!partial && k > seed) {
            error.resize(k);
            for (int i = 0; i < k; ++i) error[i] = square[i] * inverse_ntt[i];
            ntt_ifft(error);
            fill(error.begin(), error.begin() + k / 2, mint(0));
            ntt.transform(error, 0);
            for (int i = 0; i < k; ++i) error[i] *= inverse_ntt[i];
            ntt_ifft(error);
            inverse.v.resize(k);
            for (int i = k / 2; i < k; ++i) inverse[i] = -error[i];
        }
        for (auto &x : square) x *= x;
        ntt_ifft(square);
        for (int i = 0; i < min(k, terms); ++i) square[i] -= v[lead + i];
        for (int i = k; i < min(2 * k, terms); ++i) square[i - k] -= v[lead + i];
        if (partial) {
            square.resize(rest);
            poly correction(move(square));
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
