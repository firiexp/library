#ifndef FIRIEXP_LIBRARY_FPS_CORE_FFT_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_FFT_CPP

#include "../../math/convolution/integer_convolution.cpp"
#include "../../math/modular/modint_base.cpp"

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

struct ArbitraryModPoly {
    using mint = modint<MOD>;
    vector<mint> v;
    ArbitraryModPoly() = default;
    explicit ArbitraryModPoly(int n) : v(n) {}
    explicit ArbitraryModPoly(vector<mint> vv) : v(std::move(vv)) {}
    int size() const { return (int)v.size(); }
    void shrink() {
        while (!v.empty() && v.back() == mint(0)) v.pop_back();
    }
    ArbitraryModPoly& cut(int len) & {
        assert(len >= 0);
        if (len < size()) v.resize(len);
        return *this;
    }
    ArbitraryModPoly cut(int len) && {
        cut(len);
        return std::move(*this);
    }
    mint& operator[](int i) { return v[i]; }
    const mint& operator[](int i) const { return v[i]; }
    ArbitraryModPoly& operator+=(const ArbitraryModPoly &a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] += a.v[i];
        return *this;
    }
    ArbitraryModPoly& operator-=(const ArbitraryModPoly &a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] -= a.v[i];
        return *this;
    }
    ArbitraryModPoly& operator+=(const mint &c) {
        if (v.empty()) v.resize(1);
        v[0] += c;
        return *this;
    }
    ArbitraryModPoly& operator-=(mint c) { return *this += -c; }
    ArbitraryModPoly& operator*=(mint c) {
        for (auto &x : v) x *= c;
        return *this;
    }
    ArbitraryModPoly& operator*=(const ArbitraryModPoly &a) {
        int n = size(), m = a.size();
        if (n == 0 || m == 0) {
            v.clear();
            return *this;
        }
        if (n == 1 || m == 1) {
            mint scalar = m == 1 ? a.v[0] : v[0];
            if (n == 1 && m > 1) v = a.v;
            return *this *= scalar;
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
    ArbitraryModPoly operator+(const mint &c) const {
        ArbitraryModPoly result(*this);
        result += c;
        return result;
    }
    ArbitraryModPoly operator-(mint c) const { return *this + (-c); }
    ArbitraryModPoly operator-() const {
        ArbitraryModPoly result(*this);
        for (auto &x : result.v) x = -x;
        return result;
    }
    friend ArbitraryModPoly operator*(ArbitraryModPoly f, mint c) {
        f *= c;
        return f;
    }
    friend ArbitraryModPoly operator*(mint c, ArbitraryModPoly f) {
        f *= c;
        return f;
    }
    ArbitraryModPoly operator+(const ArbitraryModPoly &a) const { return ArbitraryModPoly(*this) += a; }
    ArbitraryModPoly operator-(const ArbitraryModPoly &a) const { return ArbitraryModPoly(*this) -= a; }
    ArbitraryModPoly operator*(const ArbitraryModPoly &a) const {
        ArbitraryModPoly result(*this);
        result *= a;
        return result;
    }

    mint eval(mint x) const {
        mint y = 0;
        for (int i = size() - 1; i >= 0; --i) y = y * x + v[i];
        return y;
    }

    ArbitraryModPoly pre(int deg) const {
        assert(deg >= 0);
        ArbitraryModPoly result(deg);
        copy_n(v.begin(), min(size(), deg), result.v.begin());
        return result;
    }

    ArbitraryModPoly rev(int deg = -1) const {
        ArbitraryModPoly result = pre(deg == -1 ? size() : deg);
        reverse(result.v.begin(), result.v.end());
        return result;
    }

    ArbitraryModPoly diff() const {
        ArbitraryModPoly result(max(0, size() - 1));
        for (int i = 1; i < size(); ++i) result[i - 1] = v[i] * mint(i);
        return result;
    }

    ArbitraryModPoly integral() const {
        int n = size();
        assert((unsigned int)n < MOD);
        ArbitraryModPoly result(n + 1);
        if (n == 0) return result;
        result[1] = 1;
        for (int i = 2; i <= n; ++i) result[i] = -mint(MOD / i) * result[MOD % i];
        for (int i = 1; i <= n; ++i) result[i] *= v[i - 1];
        return result;
    }

    ArbitraryModPoly inv(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && !v.empty());
        if (deg == 0) return ArbitraryModPoly();
        ArbitraryModPoly result(vector<mint>{v[0].inv()});
        if (deg <= 1 || size() == 1) return result.pre(deg);
        while (result.size() < deg) {
            int m = result.size(), next = m + min(m, deg - m);
            ArbitraryModPoly product = pre(min(size(), next)) * result;
            product.v.resize(next);
            ArbitraryModPoly error(vector<mint>(product.v.begin() + m, product.v.end()));
            error *= result;
            result.v.resize(next);
            for (int i = m; i < next; ++i) result[i] = -error[i - m];
        }
        return result;
    }

    pair<ArbitraryModPoly, ArbitraryModPoly> divmod(const ArbitraryModPoly &a) const {
        ArbitraryModPoly f(*this), g(a);
        f.shrink();
        g.shrink();
        assert(!g.v.empty());
        if (f.size() < g.size()) return {ArbitraryModPoly(), std::move(f)};
        if (g.size() == 1) {
            mint inverse = g[0].inv();
            for (auto &x : f.v) x *= inverse;
            return {std::move(f), ArbitraryModPoly()};
        }
        int n = f.size() - g.size() + 1;
        ArbitraryModPoly q(vector<mint>(f.v.rbegin(), f.v.rbegin() + n));
        ArbitraryModPoly divisor(vector<mint>(g.v.rbegin(), g.v.rbegin() + min(n, g.size())));
        q *= divisor.inv(n);
        q.v.resize(n);
        reverse(q.v.begin(), q.v.end());
        f -= g * q;
        f.v.resize(g.size() - 1);
        f.shrink();
        return {std::move(q), std::move(f)};
    }

    ArbitraryModPoly mod(const ArbitraryModPoly &a) const { return divmod(a).second; }

    ArbitraryModPoly log(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= MOD && !v.empty() && v[0] == mint(1));
        if (deg <= 1 || size() == 1) return ArbitraryModPoly(deg);
        ArbitraryModPoly derivative = pre(min(size(), deg)).diff();
        derivative *= inv(deg - 1);
        derivative.v.resize(deg - 1);
        return derivative.integral();
    }

    ArbitraryModPoly exp(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= MOD && (v.empty() || v[0] == mint(0)));
        ArbitraryModPoly result(vector<mint>{1});
        if (deg <= 1 || size() <= 1) return result.pre(deg);
        while (result.size() < deg) {
            int m = result.size(), next = m + min(m, deg - m);
            ArbitraryModPoly logarithm = result.log(next);
            ArbitraryModPoly delta(next - m);
            for (int i = m; i < next; ++i) {
                delta[i - m] = (i < size() ? v[i] : mint(0)) - logarithm[i];
            }
            delta *= result;
            result.v.insert(result.v.end(), delta.v.begin(), delta.v.begin() + (next - m));
        }
        return result;
    }

    ArbitraryModPoly pow(long long k, int deg = -1) const {
        if (deg == -1) deg = size();
        assert(k >= 0 && deg >= 0);
        if (k == 1) return pre(deg);
        ArbitraryModPoly result(deg);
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
        ArbitraryModPoly base(vector<mint>(v.begin() + lead, v.begin() + end));
        base.shrink();
        ArbitraryModPoly power(vector<mint>{1});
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
};

/**
 * @brief 任意MOD畳み込み(3 NTT + Garner)
 */

#endif
