#ifndef FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_NTT_CPP

#include "../../math/internal/ntt_radix4.cpp"
#include "../../math/modular/modint_base.cpp"

constexpr int ntt_mod = 998244353, ntt_root = 3;
#ifndef NTT_NAIVE_MUL_THRESHOLD
#define NTT_NAIVE_MUL_THRESHOLD 3072
#endif
#ifndef NTT_NAIVE_MUL_MIN_DIM
#define NTT_NAIVE_MUL_MIN_DIM 48
#endif
#ifndef NTT_NAIVE_MUL_SHORT_DIM
#define NTT_NAIVE_MUL_SHORT_DIM 16
#endif
#ifndef FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
using mint = modint<ntt_mod>;
#define FIRIEXP_LIBRARY_MINT_ALIAS_DEFINED
#else
static_assert(mint::get_mod() == ntt_mod, "NTT requires mint with MOD = 998244353");
#endif

using NTT = NttPlan<ntt_mod, ntt_root, mint>;
NTT ntt;

void ntt_ifft(vector<mint>& a) {
    ntt.transform(a, 1);
    mint iz = ntt.inv_size((int)a.size());
    for (auto& x : a) x *= iz;
}

mint ntt_inv_size(int n) { return ntt.inv_size(n); }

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

struct poly {
    friend void firiexp_ntt(poly &a, bool inverse) {
        if (inverse) ntt_ifft(a.v);
        else ntt.transform(a.v, 0);
    }

    vector<mint> v;
    poly() = default;
    explicit poly(int n) : v(n) {};
    explicit poly(vector<mint> vv) : v(std::move(vv)) {};
    int size() const {return (int)v.size(); }
    void shrink() {
        while (!v.empty() && v.back() == mint(0)) v.pop_back();
    }
    poly& cut(int len) & {
        assert(len >= 0);
        if (len < size()) v.resize(len);
        return *this;
    }
    poly cut(int len) && {
        cut(len);
        return std::move(*this);
    }
    inline mint& operator[] (int i) {return v[i]; }
    inline const mint& operator[] (int i) const {return v[i]; }
    poly& operator+=(const poly &a) {
        this->v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) this->v[i] += a.v[i];
        return *this;
    }
    poly &operator+=(const mint &r) {
        if (v.empty()) v.resize(1);
        v[0] += r;
        return *this;
    }
    poly& operator-=(mint scalar) {
        return *this += -scalar;
    }
    poly& operator-=(const poly &a) {
        this->v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) this->v[i] -= a.v[i];
        return *this;
    }
    poly& operator*=(mint scalar) {
        for (auto &x : v) x *= scalar;
        return *this;
    }
    poly& operator*=(const poly &a) {
        const int n = size();
        const int m = a.size();
        if (n == 0 || m == 0) {
            v.clear();
            return *this;
        }
        if (n == 1 || m == 1) {
            const mint scalar = n == 1 ? v[0] : a.v[0];
            if (n == 1) v = a.v;
            return *this *= scalar;
        }
        if (use_naive_mul(n, m)) {
            vector<mint> res(n + m - 1);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < m; ++j) {
                    res[i + j] += v[i] * a.v[j];
                }
            }
            v = std::move(res);
            return *this;
        }
        int length = n + m - 1;
        const int degree = length - 1;
        if ((degree & (degree - 1)) == 0) {
            mint high = v.back() * a.v.back();
            v.reserve(length);
            multiply_ntt_unscaled(a, degree);
            *this *= ntt_inv_size(degree);
            v[0] -= high;
            v.push_back(high);
            return *this;
        }
        multiply_ntt_unscaled(a, length);
        mint iz = ntt_inv_size(size());
        v.resize(length);
        return *this *= iz;
    }

    friend poly middle_product(poly left, const poly& right) {
        int first = left.size() - 1, end = right.size();
        assert(0 <= first && first < end);
        if (first == 0 || use_naive_mul(left.size(), end)) {
            left *= right;
            left.v.resize(end);
            left.v.erase(left.v.begin(), left.v.begin() + first);
            return left;
        }
        left.multiply_ntt_unscaled(right, end);
        mint iz = ntt_inv_size(left.size());
        poly result(end - first);
        for (int i = first; i < end; ++i) result[i - first] = left[i] * iz;
        return result;
    }

private:
    static bool use_naive_mul(int n, int m) {
        return min(n, m) <= NTT_NAIVE_MUL_SHORT_DIM ||
               (1LL * n * m <= NTT_NAIVE_MUL_THRESHOLD && min(n, m) <= NTT_NAIVE_MUL_MIN_DIM);
    }

    void multiply_ntt_unscaled(const poly& a, int length) {
        int sz = 1;
        while (sz < length) sz <<= 1;
        this->v.resize(sz);
        ntt.transform(this->v, 0);
        if (this == &a) {
            for (int i = 0; i < sz; ++i) this->v[i] *= this->v[i];
        } else {
            static thread_local vector<mint> b;
            b.assign(a.v.begin(), a.v.end());
            b.resize(sz);
            ntt.transform(b, 0);
            for(int i = 0; i < sz; ++i) this->v[i] *= b[i];
        }
        ntt.transform(this->v, 1);
    }

public:
    poly operator+(const poly &a) const {
        poly ret(*this);
        ret += a;
        return ret;
    }
    poly operator+(const mint &v) const {
        poly ret(*this);
        ret += v;
        return ret;
    }
    poly operator-() const {
        poly ret(*this);
        for (auto &x : ret.v) x = -x;
        return ret;
    }
    poly operator-(mint scalar) const {
        return *this + (-scalar);
    }
    poly operator-(const poly &a) const {
        poly ret(*this);
        ret -= a;
        return ret;
    }
    friend poly operator*(poly f, mint scalar) {
        f *= scalar;
        return f;
    }
    friend poly operator*(mint scalar, poly f) {
        f *= scalar;
        return f;
    }
    poly operator*(const poly &a) const {
        poly ret(*this);
        ret *= (this == &a ? ret : a);
        return ret;
    }
    poly rev(int deg = -1) const {
        poly ret(*this);
        if (deg != -1) ret.v.resize(deg);
        reverse(ret.v.begin(), ret.v.end());
        return ret;
    }

    pair<poly, poly> divmod(const poly &a) const {
        poly f(*this), g(a);
        f.shrink();
        g.shrink();
        assert(!g.v.empty());
        if (f.size() < g.size()) return {poly(), f};
        int need = f.size() - g.size() + 1;
        if (min(g.size(), need) <= 16 || 1LL * g.size() * need <= 4096) {
            poly q(need);
            mint inv_lead = g.v.back() == mint(1) ? mint(1) : g.v.back().inv();
            for (int i = need - 1; i >= 0; --i) {
                mint c = f[i + g.size() - 1] * inv_lead;
                q[i] = c;
                for (int j = 0; j + 1 < g.size(); ++j) f[i + j] -= c * g[j];
            }
            f.v.resize(g.size() - 1);
            f.shrink();
            return {std::move(q), std::move(f)};
        }
        poly q = (f.rev().pre(need) * g.rev().inv(need)).pre(need).rev();
        poly r = f - g * q;
        r = r.pre(g.size() - 1);
        r.shrink();
        return {q, r};
    }

    poly mod(const poly &a) const {
        return divmod(a).second;
    }

    mint eval(mint x) const {
        mint y = 0;
        for (int i = size() - 1; i >= 0; --i) y = y * x + v[i];
        return y;
    }

    poly pre(int sz) const {
        poly ret(sz);
        for (int i = 0; i < min<int>(sz, v.size()); ++i) {
            ret[i] = v[i];
        }
        return ret;
    }

    poly diff() const {
        const int n = (int)this->size();
        poly ret(max(0, n - 1));
        mint one(1), coeff(1);
        for (int i = 1; i < n; i++) {
            ret[i - 1] = v[i] * coeff;
            coeff += one;
        }
        return ret;
    }

    poly integral() const {
        const int n = (int)this->size();
        poly ret(n + 1);
        ret[0] = mint(0);
        static vector<mint> invs = {mint(0), mint(1)};
        if ((int)invs.size() <= n) {
            int old = (int)invs.size();
            invs.resize(n + 1);
            for (int i = old; i <= n; ++i) invs[i] = mint(ntt_mod - ntt_mod / i) * invs[ntt_mod % i];
        }
        for (int i = 0; i < n; i++) ret[i + 1] = v[i] * invs[i + 1];
        return ret;
    }

    poly inv(int deg = -1) const {
        assert(!v.empty() && v[0] != mint(0));
        if (deg == -1) deg = size();
        if (deg == 0) return poly();
        poly res(deg);
        res[0] = v[0].inv();
        pair<int, mint> terms[16];
        int count = 0;
        for (int i = 1; i < min(size(), deg); ++i) if (v[i] != mint(0)) {
            if (count == 16) {
                ++count;
                break;
            }
            terms[count++] = {i, -v[i] * res[0]};
        }
        if (count <= 16) {
            if (count == 0) return res;
            for (int i = 1; i < deg; ++i) {
                unsigned long long sum = 0;
                for (int j = 0; j < count && terms[j].first <= i; ++j) {
                    sum += (unsigned long long)terms[j].second.val * res[i - terms[j].first].val;
                }
                res[i] = mint::raw(sum % ntt_mod);
            }
            return res;
        }
        vector<mint> f, g;
        int length = 1;
        while (length < deg) length <<= 1;
        f.reserve(length);
        g.reserve(length);
        for (int d = 1; d < deg; d <<= 1) {
            int rest = deg - d;
            int len = d >= 64 && rest <= d / 4 ? d : 2 * d;
            f.assign(len, mint(0));
            g.resize(len);
            copy_n(v.begin(), min(size(), len), f.begin());
            copy_n(res.v.begin(), d, g.begin());
            ntt.transform(f, 0);
            ntt.transform(g, 0);
            for (int i = 0; i < len; ++i) f[i] *= g[i];
            if (len == d) {
                ntt_ifft(f);
                f[0] -= 1;
                poly high(rest), low(rest);
                for (int i = 0; i < rest && i + d < size(); ++i) high[i] = v[i + d];
                for (int i = 0; i < rest; ++i) low[i] = res[i];
                high *= low;
                high.v.resize(rest);
                for (int i = 0; i < rest; ++i) high[i] += f[i];
                high *= low;
                for (int i = 0; i < rest; ++i) res[d + i] = -high[i];
                return res;
            }
            ntt.transform(f, 1);
            fill(f.begin(), f.begin() + d, mint(0));
            ntt.transform(f, 0);
            for (int i = 0; i < len; ++i) f[i] *= g[i];
            ntt.transform(f, 1);
            mint scale = ntt_inv_size(2 * d);
            scale *= -scale;
            for (int i = d; i < min(2 * d, deg); ++i) res[i] = f[i] * scale;
        }
        return res;
    }

    poly log(int deg = -1) const {
        assert(!v.empty() && v[0] == mint(1));
        if (deg == -1) deg = (int)this->size();
        if (deg == 0) return poly();
        poly derivative(min(size(), deg) - 1);
        for (int i = 1; i <= derivative.size(); ++i) derivative[i - 1] = v[i] * mint(i);
        derivative *= inv(deg - 1);
        derivative.v.resize(deg - 1);
        return derivative.integral();
    }

    poly exp(int deg = -1) const {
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

    poly pow(long long k, int deg = -1) const {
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

    poly sqrt(int deg = -1) const {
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

    vector<mint> multipoint_eval(const vector<mint> &xs) const;
};

/**
 * @brief NTT・形式的冪級数(NTT/FPS)
 */

#endif
