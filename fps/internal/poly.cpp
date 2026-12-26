#ifndef FIRIEXP_LIBRARY_FPS_INTERNAL_POLY_CPP
#define FIRIEXP_LIBRARY_FPS_INTERNAL_POLY_CPP

#include "ntt_base.cpp"

#ifndef NTT_NAIVE_MUL_THRESHOLD
#define NTT_NAIVE_MUL_THRESHOLD 3072
#endif
#ifndef NTT_NAIVE_MUL_MIN_DIM
#define NTT_NAIVE_MUL_MIN_DIM 48
#endif
#ifndef NTT_NAIVE_MUL_SHORT_DIM
#define NTT_NAIVE_MUL_SHORT_DIM 16
#endif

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

    poly log(int deg = -1) const;
    poly exp(int deg = -1) const;
    poly pow(long long k, int deg = -1) const;
    poly sqrt(int deg = -1) const;
    vector<mint> multipoint_eval(const vector<mint> &xs) const;
};

#endif

/**
 * @brief 多項式の基本演算
 */
