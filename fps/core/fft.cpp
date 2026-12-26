#ifndef FIRIEXP_LIBRARY_FPS_CORE_FFT_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_FFT_CPP

#include "../../math/convolution/integer_convolution.cpp"
#include "../../math/modular/modint_base.cpp"

namespace ArbitraryConvolution {
    constexpr int naive_mod_threshold = 128;

    inline vector<unsigned int> convolution_mod(const vector<unsigned int> &a, const vector<unsigned int> &b) {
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
    ArbitraryModPoly(initializer_list<mint> il) : v(il) {}
    int size() const { return (int)v.size(); }
    auto begin() { return v.begin(); }
    auto end() { return v.end(); }
    auto begin() const { return v.begin(); }
    auto end() const { return v.end(); }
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
        assert((unsigned int)n < least_factor());
        ArbitraryModPoly result(n + 1);
        if (n == 0) return result;
        fill_reciprocals(result.v);
        for (int i = 1; i <= n; ++i) result[i] *= v[i - 1];
        return result;
    }

private:
    struct FixedProduct {
        vector<mint> &factor;
        int width;
        vector<ArbitraryConvolution::NTT1::mint> first;
        vector<ArbitraryConvolution::NTT2::mint> second;
        vector<ArbitraryConvolution::NTT3::mint> third;

        explicit FixedProduct(vector<mint> &v) : factor(v), width(1) {
            assert(v.size() <= (1u << (ArbitraryConvolution::NTT3::max_base - 1)));
            while (width < (int)v.size()) width *= 2;
        }

        template<class N>
        vector<typename N::mint> transform(const N &ntt, const vector<mint> &a, int count) const {
            vector<typename N::mint> f(2 * width);
            for (int i = 0; i < count; ++i) f[i] = a[i].val;
            ntt.ntt(f, false);
            return f;
        }

        template<bool Square = false>
        vector<mint> slice(const vector<mint> &a, int offset, int count) {
            if (!Square && offset == 0 && count <= width / 2) {
                ArbitraryModPoly low(vector<mint>(factor.begin(), factor.begin() + count));
                low *= ArbitraryModPoly(a);
                low.v.resize(count);
                return std::move(low.v);
            }
            using namespace ArbitraryConvolution::internal;
            auto convolve = [&](const auto &ntt, auto &f) {
                if (f.empty()) f = transform(ntt, factor, (int)factor.size());
                auto g = Square ? std::move(f) : transform(ntt, a, min((int)a.size(), offset + count));
                if constexpr (Square) {
                    for (auto &x : g) x *= x;
                } else {
                    for (int i = 0; i < 2 * width; ++i) g[i] *= f[i];
                }
                ntt.ntt(g, true);
                auto scale = ntt.inv_size(2 * width);
                vector<unsigned> r(count);
                for (int i = 0; i < count; ++i) r[i] = (g[i + offset] * scale).val;
                return r;
            };
            auto x = convolve(ntt1(), first);
            auto y = convolve(ntt2(), second);
            auto z = convolve(ntt3(), third);
            vector<mint> result(count);
            for (int i = 0; i < count; ++i) result[i] = mint::raw(combine_mod<MOD>(x[i], y[i], z[i]));
            return result;
        }

        void extend_inverse(const vector<mint> &f, int count) {
            auto error = slice(f, width, count);
            error = slice(error, 0, count);
            factor.resize(width + count);
            for (int i = 0; i < count; ++i) factor[width + i] = -error[i];
        }
    };

    static mint recurrence_sum(const vector<mint> &f, const vector<mint> &g, int i) {
        using U = unsigned long long;
        constexpr U square = (MOD - 1ULL) * (MOD - 1ULL);
        constexpr U batch = (~0ULL - (MOD - 1)) / max(1ULL, square);
        int last = min(i, (int)f.size() - 1);
        U sum = 0;
        for (int j = 1; j <= last;) {
            int end = j + (int)min<U>(batch, last - j + 1);
            for (; j < end; ++j) sum += U(f[j].val) * g[i - j].val;
            sum %= MOD;
        }
        return mint::raw(sum);
    }

    static void fill_reciprocals(vector<mint> &a) {
        a[1] = 1;
        for (unsigned i = 2; i < a.size(); ++i) a[i] = -mint(MOD / i) * a[MOD % i];
    }

    static constexpr unsigned least_factor() {
        if (MOD % 2 == 0) return 2;
        for (unsigned d = 3; d <= MOD / d; d += 2) if (MOD % d == 0) return d;
        return MOD;
    }

    static bool use_series(int degree, int count, long long k) {
        while (degree < count - 1 && k > 1) {
            degree += min(degree, count - 1 - degree);
            k >>= 1;
        }
        constexpr int log_cost = 2 * 5 + 2 * 3;
        constexpr int exp_cost = 8 + 12;
        int left = log_cost + exp_cost;
        for (; k > 1 && left > 0; k >>= 1) left -= 4 + 4 * (k & 1);
        return left <= 0;
    }

    void direct_square(int count) {
        int n = min(count, 2 * size() - 1);
        vector<mint> res(n);
        for (int i = 0; 2 * i < n; ++i) {
            res[2 * i] += v[i] * v[i];
            mint twice = v[i] + v[i];
            for (int j = i + 1; j < min(size(), n - i); ++j) res[i + j] += twice * v[j];
        }
        v = std::move(res);
    }

    int direct_length(int deg) const {
        constexpr int limit = ArbitraryConvolution::naive_mod_threshold;
        int length = 1;
        while (length <= limit) length *= 2;
        return size() <= limit ? deg : min(deg, length);
    }

public:
    ArbitraryModPoly inv(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && !v.empty());
        if (!deg) return ArbitraryModPoly();
        int length = direct_length(deg);
        ArbitraryModPoly result(length);
        result[0] = v[0].inv();
        if (size() == 1) return result;
        for (int i = 1; i < length; ++i) result[i] = -recurrence_sum(v, result.v, i) * result[0];
        result.v.reserve(deg);
        for (int m = length; m < deg; m *= 2) {
            FixedProduct inverse(result.v);
            inverse.extend_inverse(v, min(m, deg - m));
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
    ArbitraryModPoly& operator/=(const ArbitraryModPoly &a) { return *this = divmod(a).first; }
    ArbitraryModPoly& operator%=(const ArbitraryModPoly &a) { return *this = divmod(a).second; }
    ArbitraryModPoly operator/(const ArbitraryModPoly &a) const { return divmod(a).first; }
    ArbitraryModPoly operator%(const ArbitraryModPoly &a) const { return divmod(a).second; }

    ArbitraryModPoly log(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= least_factor() && !v.empty() && v[0] == mint(1));
        if (deg <= 1 || size() == 1) return ArbitraryModPoly(deg);
        ArbitraryModPoly derivative = pre(min(size(), deg)).diff();
        derivative *= inv(deg - 1);
        derivative.v.resize(deg - 1);
        return derivative.integral();
    }

    ArbitraryModPoly exp(int deg = -1) const {
        if (deg == -1) deg = size();
        assert(deg >= 0 && (unsigned int)deg <= least_factor() && (v.empty() || v[0] == mint(0)));
        if (deg == 0) return ArbitraryModPoly();
        int length = direct_length(deg);
        ArbitraryModPoly result(length);
        result[0] = 1;
        if (deg == 1 || size() <= 1) return result;
        vector<mint> xdf(min(deg, size())), recip(deg);
        for (int i = 1; i < (int)xdf.size(); ++i) xdf[i] = v[i] * mint(i);
        fill_reciprocals(recip);
        for (int i = 1; i < length; ++i) result[i] = recurrence_sum(xdf, result.v, i) * recip[i];
        if (length == deg) return result;
        result.v.reserve(deg);
        auto g = result.inv(length);
        for (int m = length; m < deg; m *= 2) {
            int count = min(m, deg - m);
            FixedProduct f(result.v), inverse(g.v);
            auto delta = f.slice(xdf, m, count);
            delta = inverse.slice(delta, 0, count);
            for (int i = 0; i < count; ++i) delta[i] *= recip[m + i];
            delta = f.slice(delta, 0, count);
            result.v.insert(result.v.end(), delta.begin(), delta.end());
            if (2 * m < deg) inverse.extend_inverse(result.v, m);
        }
        return result;
    }

    ArbitraryModPoly pow(long long k, int deg = -1) const {
        if (deg == -1) deg = size();
        assert(k >= 0 && deg >= 0);
        if (k == 1) return pre(deg);
        if (deg == 0) return ArbitraryModPoly();
        if (k == 0) {
            ArbitraryModPoly one(deg);
            one[0] = 1;
            return one;
        }
        int lead = 0, end = min(size(), deg);
        while (lead < end && v[lead] == mint(0)) ++lead;
        if (lead == end || lead > (deg - 1) / k) return ArbitraryModPoly(deg);
        int shift = int(lead * k), remaining = deg - shift;
        end = lead + min(end - lead, remaining);
        ArbitraryModPoly base(vector<mint>(v.begin() + lead, v.begin() + end));
        base.shrink();
        ArbitraryModPoly power;
        constexpr unsigned smallest_prime = least_factor();
        long long inv, y;
        if (base.size() == 1) {
            power.v.push_back(base[0].pow(k));
        } else if ((unsigned)remaining <= smallest_prime && use_series(base.size() - 1, remaining, k) &&
                   extgcd<long long>(base[0].val, MOD, inv, y) == 1) {
            mint scale = base[0].pow(k);
            base *= mint(inv);
            if (base.size() <= ArbitraryConvolution::naive_mod_threshold) {
                auto weighted = base;
                mint factor = mint(k) + 1;
                for (int j = 1; j < base.size(); ++j) weighted[j] *= mint(j) * factor;
                power.v.resize(remaining);
                fill_reciprocals(power.v);
                power[0] = scale;
                for (int i = 1; i < remaining; ++i) {
                    power[i] = recurrence_sum(weighted.v, power.v, i) * power[i]
                             - recurrence_sum(base.v, power.v, i);
                }
            } else {
                power = (base.log(remaining) * mint(k)).exp(remaining);
                power *= scale;
            }
        } else {
            constexpr int limit = ArbitraryConvolution::naive_mod_threshold;
            while (k > 1) {
                FixedProduct product(base.v);
                if (k & 1) {
                    if (power.v.empty()) power = base;
                    else if (power.size() <= limit) (power *= base).cut(remaining);
                    else power.v = product.slice(power.v, 0, min(remaining, base.size() + power.size() - 1));
                }
                if (base.size() <= limit) base.direct_square(remaining);
                else base.v = product.slice<true>(base.v, 0, min(remaining, 2 * base.size() - 1));
                k >>= 1;
            }
            if (power.v.empty()) power = std::move(base);
            else (power *= base).cut(remaining);
        }
        if (shift == 0) {
            power.v.resize(deg);
            return power;
        }
        ArbitraryModPoly result(deg);
        copy(power.v.begin(), power.v.end(), result.v.begin() + shift);
        return result;
    }
};

/**
 * @brief 任意MOD畳み込み(3 NTT + Garner)
 */

#endif
