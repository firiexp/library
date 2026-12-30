#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned int;
using ull = unsigned long long;
inline constexpr int MOD = 1000000007;

#include "../util/basic/fastio.cpp"
#include "../fps/core/fft.cpp"

using mint = ArbitraryModPoly::mint;

inline vector<uint> naive(const vector<uint> &a, const vector<uint> &b) {
    if (a.empty() || b.empty()) return {};
    vector<uint> result(a.size() + b.size() - 1);
    for (size_t i = 0; i < a.size(); ++i)
        for (size_t j = 0; j < b.size(); ++j)
            result[i + j] = (result[i + j] + ull(a[i]) * b[j]) % MOD;
    return result;
}

inline void check(const vector<uint> &a, const vector<uint> &b) {
    auto expected = naive(a, b);
    assert(ArbitraryConvolution::convolution_mod(a, b) == expected);
    assert(ArbitraryConvolution::convolution_mod(b, a) == expected);
    ArbitraryModPoly p{vector<mint>(a.begin(), a.end())}, q{vector<mint>(b.begin(), b.end())};
    const auto original_p = p.v, original_q = q.v;
    auto compare = [&](const ArbitraryModPoly &value) {
        assert(value.size() == int(expected.size()));
        for (int i = 0; i < value.size(); ++i) assert(value[i].val == expected[i]);
    };
    compare(p * q);
    compare(q * p);
    assert(p.v == original_p && q.v == original_q);
    p *= q;
    compare(p);
    assert(q.v == original_q);
}

inline void self_check() {
    mt19937 rng(216);
    auto random_vector = [&](int n) {
        vector<uint> values(n);
        for (uint &x : values) x = rng();
        return values;
    };
    for (int n = 0; n <= 20; ++n)
        for (int m = 0; m <= 20; ++m) check(random_vector(n), random_vector(m));
    for (int n : {1, 2, 47, 48, 49, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513}) {
        auto a = random_vector(n);
        auto expected = naive(a, a);
        ArbitraryModPoly p{vector<mint>(a.begin(), a.end())};
        p *= p;
        assert(p.size() == int(expected.size()));
        for (int i = 0; i < p.size(); ++i) assert(p[i].val == expected[i]);
        assert(ArbitraryConvolution::convolution_mod(a, a) == expected);
        for (int m : {0, 1, 2, 47, 48, 49, 63, 64, 65, 127, 128, 129}) check(a, random_vector(m));
    }
    for (int total : {255, 256, 257, 511, 512, 513, 1023, 1024, 1025}) {
        int n = total / 2, m = total - n + 1;
        check(random_vector(n), random_vector(m));
        check(vector<uint>(n, MOD - 1), vector<uint>(m, MOD - 1));
    }
    for (int m : {129, 257}) {
        for (int dx : {1, 1000000}) {
            ull limit = 167772161ULL * (dx == 1 ? 1 : 469762049);
            for (uint dy = (limit - 1) / m / dx; dy <= (limit - 1) / m / dx + 1; ++dy) {
                vector<uint> a(1733, MOD - 1), b(m, MOD - 37);
                a[31] -= dx;
                b[3] -= dy;
                check(a, b);
                reverse(b.begin(), b.end());
                check(a, b);
            }
        }
        check(random_vector(16385), random_vector(m));
        check(vector<uint>(m, MOD - 1), random_vector(2049));
        check(random_vector(2049), vector<uint>(m, 0));
    }
    check(vector<uint>(513, 0), vector<uint>(128, UINT_MAX));
    check(vector<uint>(129, UINT_MAX), vector<uint>(129, UINT_MAX));
    check(vector<uint>(513, 0), vector<uint>{0});
    check(vector<uint>{1}, random_vector(513));
    ArbitraryModPoly empty;
    empty *= empty;
    assert(empty.size() == 0);
}

inline void check_series(ArbitraryModPoly f, int deg) {
    int n = f.size();
    auto prefix = f.v;
    prefix.resize(deg);
    assert(f.pre(deg).v == prefix);
    reverse(prefix.begin(), prefix.end());
    assert(f.rev(deg).v == prefix);
    assert(f.rev().v == vector<mint>(f.v.rbegin(), f.v.rend()));
    vector<mint> derivative(max(0, n - 1));
    for (int i = 1; i < n; ++i) derivative[i - 1] = f[i] * mint(i);
    assert(f.diff().v == derivative);
    if (n < MOD) {
        vector<mint> primitive(n + 1);
        for (int i = 1; i <= n; ++i) primitive[i] = f[i - 1] / mint(i);
        assert(f.integral().v == primitive);
    }

    vector<mint> power(deg);
    if (deg > 0) power[0] = 1;
    for (int k = 0; k <= 4; ++k) {
        assert(f.pow(k, deg).v == power);
        if (deg == n) assert(f.pow(k).v == power);
        vector<mint> next(deg);
        for (int i = 0; i < deg; ++i)
            for (int j = 0; j < min(n, deg - i); ++j) next[i + j] += power[i] * f[j];
        power.swap(next);
    }
    if (n == 0) {
        vector<mint> one(deg);
        if (deg > 0) one[0] = 1;
        if (deg <= MOD) assert(f.exp(deg).v == one);
        return;
    }

    if (f[0] == mint(0)) f[0] = 1;
    vector<mint> inverse(deg);
    if (deg > 0) inverse[0] = f[0].inv();
    for (int i = 1; i < deg; ++i) {
        for (int j = 1; j <= i && j < n; ++j) inverse[i] -= f[j] * inverse[i - j];
        inverse[i] *= inverse[0];
    }
    assert(f.inv(deg).v == inverse);
    if (deg == n) assert(f.inv().v == inverse);
    if (deg > MOD) return;

    vector<mint> logarithm(deg), exponential(deg);
    if (deg > 0) exponential[0] = 1;
    for (int i = 1; i < deg; ++i) {
        mint log_term = i < n ? mint(i) * f[i] : mint(0), exp_term = 0;
        for (int j = 1; j <= i && j < n; ++j) {
            log_term -= f[j] * mint(i - j) * logarithm[i - j];
            exp_term += mint(j) * f[j] * exponential[i - j];
        }
        logarithm[i] = log_term / mint(i);
        exponential[i] = exp_term / mint(i);
    }
    f[0] = 1;
    assert(f.log(deg).v == logarithm);
    if (deg == n) assert(f.log().v == logarithm);
    f[0] = 0;
    assert(f.exp(deg).v == exponential);
    if (deg == n) assert(f.exp().v == exponential);
}

inline void check_division(const ArbitraryModPoly &f, const ArbitraryModPoly &g) {
    auto a = f.v, b = g.v;
    while (!a.empty() && a.back() == mint(0)) a.pop_back();
    while (!b.empty() && b.back() == mint(0)) b.pop_back();
    vector<mint> quotient(max(0, int(a.size()) - int(b.size()) + 1));
    for (int i = int(quotient.size()) - 1; i >= 0; --i) {
        quotient[i] = a[i + b.size() - 1] / b.back();
        for (int j = 0; j < int(b.size()); ++j) a[i + j] -= quotient[i] * b[j];
    }
    while (!a.empty() && a.back() == mint(0)) a.pop_back();
    auto [q, r] = f.divmod(g);
    assert(q.v == quotient && r.v == a);
    assert(f.mod(g).v == a);
}

inline void check_large_power() {
    mt19937 rng(364);
    for (int n : {128, 129, 257}) {
        vector<uint> a(n);
        for (auto &x : a) x = rng() % MOD;
        a[0] = MOD - 1;
        for (ll k : {31LL, 61LL, 62LL, 63LL, LLONG_MAX}) {
            constexpr int deg = 257;
            auto base = a;
            vector<uint> power{1};
            for (ll e = k; e > 0; e >>= 1) {
                if (e & 1) {
                    power = naive(power, base);
                    power.resize(deg);
                }
                base = naive(base, base);
                base.resize(deg);
            }
            ArbitraryModPoly f(vector<mint>(a.begin(), a.end()));
            assert(f.pow(k, deg).v == vector<mint>(power.begin(), power.end()));
        }
    }
}

inline void check_fps() {
    mt19937 rng(537);
    for (int n : {127, 128, 129, 1025}) {
        ArbitraryModPoly f(n);
        for (auto& x : f.v) x = rng() % MOD;
        check_series(f, 1025);
    }
    ArbitraryModPoly high(vector<mint>(1024, MOD - 1));
    for (int deg : {255, 256, 257, 383, 384, 385, 768, 769, 1024}) check_series(high, deg);
    for (int n : {0, 1, 2, 5, 17, 32, 71, 259, 513}) {
        ArbitraryModPoly f(n);
        for (auto &x : f.v) x = rng() % MOD;
        for (int deg : {0, 1, n / 2, n, n + 1}) check_series(f, deg);
        for (int i = 0; i < min(n, 3); ++i) f[i] = 0;
        check_series(f, n + 3);
        for (int m : {1, 4, 33, 189}) {
            ArbitraryModPoly g(m);
            for (auto &x : g.v) x = rng() % MOD;
            g[m - 1] = MOD - 1;
            g.v.resize(m + 2);
            check_division(f, g);
            check_division(g, g);
        }
    }
    ArbitraryModPoly shifted(vector<mint>{0, 0, 3});
    assert(shifted.pow(LLONG_MAX, 17).v == vector<mint>(17));
    ArbitraryModPoly constant(vector<mint>{3});
    assert(constant.pow(LLONG_MAX, 2).v == vector<mint>({mint(3).pow(LLONG_MAX), 0}));
    ArbitraryModPoly binomial(vector<mint>{1, 1});
    constexpr int precision = 19;
    vector<mint> frobenius(precision);
    frobenius[0] = 1;
    if constexpr (MOD < precision) frobenius[MOD] = 1;
    assert(binomial.pow(MOD, precision).v == frobenius);
}

int main() {
    ArbitraryModPoly a = {1, 2, 3, 4}, b = {1, 1};
    assert((a / b).v == a.divmod(b).first.v && (a % b).v == a.divmod(b).second.v);
    ArbitraryModPoly q = a, r = a;
    q /= b;
    r %= b;
    assert(q.v == (a / b).v && r.v == (a % b).v);
    mint total = 0;
    for (mint x : a) total += x;
    assert(total == 10);
    self_check();
    check_fps();
    check_large_power();
}
