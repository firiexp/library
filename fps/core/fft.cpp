#ifndef FIRIEXP_LIBRARY_MATH_FFT_CPP
#define FIRIEXP_LIBRARY_MATH_FFT_CPP

#include "../../math/convolution/integer_convolution.cpp"
#include "../../math/modular/modint.cpp"

namespace ArbitraryConvolution {
    constexpr int naive_mod_threshold = 128;

    vector<unsigned int> convolution_mod(const vector<unsigned int> &a, const vector<unsigned int> &b) {
        if (a.empty() || b.empty()) return {};
        if (min(a.size(), b.size()) <= naive_mod_threshold) {
            const auto &x = a.size() < b.size() ? b : a;
            const auto &y = a.size() < b.size() ? a : b;
            vector<unsigned int> res(x.size() + y.size() - 1);
            for (size_t i = 0; i < y.size(); ++i)
                for (size_t j = 0; j < x.size(); ++j)
                    res[i + j] = (1ULL * y[i] * x[j] + res[i + j]) % MOD;
            return res;
        }
        static const NTT1 ntt1;
        static const NTT2 ntt2;
        static const NTT3 ntt3;
        auto c1 = ntt1.convolution(a, b);
        auto c2 = ntt2.convolution(a, b);
        auto c3 = ntt3.convolution(a, b);
        vector<unsigned int> res(c1.size());
        for (int i = 0; i < (int)res.size(); ++i) {
            res[i] = internal::combine_mod<MOD>(c1[i], c2[i], c3[i]);
        }
        return res;
    }
}

struct poly {
    vector<mint> v;
    poly() = default;
    explicit poly(int n) : v(n) {}
    explicit poly(vector<mint> vv) : v(std::move(vv)) {}
    int size() const { return (int)v.size(); }
    poly cut(int len) {
        if (len < (int)v.size()) v.resize((size_t)len);
        return *this;
    }
    mint& operator[](int i) { return v[i]; }
    const mint& operator[](int i) const { return v[i]; }
    poly& operator+=(const poly &a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] += a.v[i];
        return *this;
    }
    poly& operator-=(const poly &a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] -= a.v[i];
        return *this;
    }
    poly& operator*=(const poly &a) {
        int n = size(), m = a.size();
        if (n == 0 || m == 0) {
            v.clear();
            return *this;
        }
        if (n == 1 || m == 1) {
            mint scalar = m == 1 ? a.v[0] : v[0];
            if (n == 1 && m > 1) v = a.v;
            for (auto &x : v) x *= scalar;
            return *this;
        }
        if (min(n, m) <= ArbitraryConvolution::naive_mod_threshold) {
            const auto &x = n < m ? a.v : v;
            const auto &y = n < m ? v : a.v;
            vector<mint> res(n + m - 1);
            for (size_t i = 0; i < y.size(); ++i)
                for (size_t j = 0; j < x.size(); ++j)
                    res[i + j].val = (1ULL * y[i].val * x[j].val + res[i + j].val) % MOD;
            v = std::move(res);
            return *this;
        }
        vector<unsigned int> x(n), y(m);
        for (int i = 0; i < n; ++i) x[i] = v[i].val;
        for (int i = 0; i < m; ++i) y[i] = a.v[i].val;
        auto z = ArbitraryConvolution::convolution_mod(x, y);
        v.resize(z.size());
        for (int i = 0; i < (int)z.size(); ++i) v[i] = z[i];
        return *this;
    }
    poly& operator/=(const poly &a) { return (*this) *= a.inv(); }
    poly operator+(const poly &a) const { return poly(*this) += a; }
    poly operator-(const poly &a) const { return poly(*this) -= a; }
    poly operator*(const poly &a) const {
        poly result(*this);
        result *= a;
        return result;
    }

    poly pre(int deg) const {
        assert(deg >= 0);
        poly result(deg);
        copy_n(v.begin(), min(size(), deg), result.v.begin());
        return result;
    }

    poly rev(int deg = -1) const {
        poly result = pre(deg == -1 ? size() : deg);
        reverse(result.v.begin(), result.v.end());
        return result;
    }

    poly diff() const {
        poly result(max(0, size() - 1));
        for (int i = 1; i < size(); ++i) result[i - 1] = v[i] * mint(i);
        return result;
    }

    poly integral() const {
        int n = size();
        assert((unsigned int)n < MOD);
        poly result(n + 1);
        if (n == 0) return result;
        result[1] = 1;
        for (int i = 2; i <= n; ++i) result[i] = -mint(MOD / i) * result[MOD % i];
        for (int i = 1; i <= n; ++i) result[i] *= v[i - 1];
        return result;
    }

    poly inv(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && !v.empty());
        poly result(vector<mint>{v[0].inv()});
        if (deg <= 1 || size() == 1) return result.pre(deg);
        while (result.size() < deg) {
            int m = result.size(), next = m + min(m, deg - m);
            poly product = pre(min(size(), next)) * result;
            product.v.resize(next);
            poly error(vector<mint>(product.v.begin() + m, product.v.end()));
            error *= result;
            result.v.resize(next);
            for (int i = m; i < next; ++i) result[i] = -error[i - m];
        }
        return result;
    }

    pair<poly, poly> divmod(const poly &a) const {
        poly f(*this), g(a);
        f.shrink();
        g.shrink();
        assert(!g.v.empty());
        if (f.size() < g.size()) return {poly(), std::move(f)};
        if (g.size() == 1) {
            mint inverse = g[0].inv();
            for (auto &x : f.v) x *= inverse;
            return {std::move(f), poly()};
        }
        int n = f.size() - g.size() + 1;
        poly q(vector<mint>(f.v.rbegin(), f.v.rbegin() + n));
        poly divisor(vector<mint>(g.v.rbegin(), g.v.rbegin() + min(n, g.size())));
        q *= divisor.inv(n);
        q.v.resize(n);
        reverse(q.v.begin(), q.v.end());
        f -= g * q;
        f.v.resize(g.size() - 1);
        f.shrink();
        return {std::move(q), std::move(f)};
    }

    poly mod(const poly &a) const { return divmod(a).second; }

    poly log(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= MOD && !v.empty() && v[0] == mint(1));
        if (deg <= 1 || size() == 1) return poly(deg);
        poly derivative = pre(min(size(), deg)).diff();
        derivative *= inv(deg - 1);
        derivative.v.resize(deg - 1);
        return derivative.integral();
    }

    poly exp(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= MOD && (v.empty() || v[0] == mint(0)));
        poly result(vector<mint>{1});
        if (deg <= 1 || size() <= 1) return result.pre(deg);
        while (result.size() < deg) {
            int m = result.size(), next = m + min(m, deg - m);
            poly logarithm = result.log(next);
            poly delta(next - m);
            for (int i = m; i < next; ++i) {
                delta[i - m] = (i < size() ? v[i] : mint(0)) - logarithm[i];
            }
            delta *= result;
            result.v.insert(result.v.end(), delta.v.begin(), delta.v.begin() + (next - m));
        }
        return result;
    }

    poly pow(long long k, int deg = -1) const {
        if (deg == -1) deg = size();
        assert(k >= 0 && deg >= 0);
        if (k == 1) return pre(deg);
        poly result(deg);
        if (deg == 0) return result;
        if (k == 0) {
            result[0] = 1;
            return result;
        }
        int lead = 0, end = min(size(), deg);
        while (lead < end && v[lead] == mint(0)) ++lead;
        if (lead == end || lead > (deg - 1) / k) return result;
        int shift = int(lead * k), remaining = deg - shift;
        end = lead + min(end - lead, remaining);
        poly base(vector<mint>(v.begin() + lead, v.begin() + end));
        base.shrink();
        poly power(vector<mint>{1});
        while (k > 0) {
            if (k & 1) {
                power *= base;
                if (power.size() > remaining) power.v.resize(remaining);
            }
            k >>= 1;
            if (k == 0) break;
            base *= base;
            if (base.size() > remaining) base.v.resize(remaining);
        }
        copy(power.v.begin(), power.v.end(), result.v.begin() + shift);
        return result;
    }

private:
    void shrink() {
        while (!v.empty() && v.back() == mint(0)) v.pop_back();
    }
};

/**
 * @brief 任意MOD畳み込み(3 NTT + Garner)
 */

#endif
