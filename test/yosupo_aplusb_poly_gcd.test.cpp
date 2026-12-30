#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/core/poly_gcd.cpp"

using Coeffs = vector<mint>;

inline void trim(Coeffs& f) {
    while (!f.empty() && f.back() == mint(0)) f.pop_back();
}

inline Coeffs remainder(Coeffs f, const Coeffs& g) {
    mint scale = g.back().inv();
    while (f.size() >= g.size()) {
        int shift = f.size() - g.size();
        mint lead = f.back() * scale;
        for (int i = 0; i < (int)g.size(); ++i) f[shift + i] -= lead * g[i];
        trim(f);
    }
    return f;
}

inline Coeffs ordinary_gcd(Coeffs f, Coeffs g) {
    while (!g.empty()) {
        Coeffs r = remainder(f, g);
        f = std::move(g);
        g = std::move(r);
    }
    if (!f.empty()) {
        mint scale = f.back().inv();
        for (auto& c : f) c *= scale;
    }
    return f;
}

inline void add_product(Coeffs& sum, const Coeffs& f, const Coeffs& g) {
    if (f.empty() || g.empty()) return;
    sum.resize(max(sum.size(), f.size() + g.size() - 1));
    for (int i = 0; i < (int)f.size(); ++i) {
        for (int j = 0; j < (int)g.size(); ++j) sum[i + j] += f[i] * g[j];
    }
    trim(sum);
}

inline void check(Coeffs f, Coeffs g) {
    poly a(f), b(g);
    trim(f);
    trim(g);
    auto [d, x, y] = poly_extgcd(a, b);
    assert(d.v == ordinary_gcd(f, g));
    assert(x.v.empty() || x.v.back() != mint(0));
    assert(y.v.empty() || y.v.back() != mint(0));
    if (f.empty() && g.empty()) assert(x.v.empty() && y.v.empty());
    Coeffs identity;
    add_product(identity, f, x.v);
    add_product(identity, g, y.v);
    assert(identity == d.v);

    if (g.empty()) return;
    auto inverse = poly_inv_mod(a, b);
    assert(inverse.has_value() == (d.v == Coeffs{1}));
    if (inverse) {
        assert(inverse->v.size() < g.size());
        assert(inverse->v.empty() || inverse->v.back() != mint(0));
        Coeffs difference{-1};
        add_product(difference, f, inverse->v);
        assert(remainder(difference, g).empty());
    }
}

int main() {
    vector<Coeffs> small{{}, {0, 0}, {7, 0}, {0, 3}, {3, 2, 0}, {6, 4}, {3, 5, 2}};
    for (const auto& f : small) {
        for (const auto& g : small) check(f, g);
    }
    mt19937 rng(570);
    auto random_poly = [&](int n) {
        Coeffs f(n);
        for (auto& x : f) x = rng() % ntt_mod;
        return f;
    };
    for (int t = 0; t < 500; ++t) {
        Coeffs f = random_poly(rng() % 151);
        Coeffs g = random_poly(rng() % 151);
        if (t % 3 == 0) {
            Coeffs factor = random_poly(2 + rng() % 25), a, b;
            add_product(a, f, factor);
            add_product(b, g, factor);
            f = std::move(a);
            g = std::move(b);
        }
        f.resize(f.size() + rng() % 4);
        g.resize(g.size() + rng() % 4);
        check(f, g);
    }
    for (int n : {63, 64, 65, 127, 128, 129, 255, 256, 257}) {
        Coeffs f = random_poly(n), g = f;
        g[0] += 1;
        check(f, g);
        g = random_poly(n / 2);
        for (int steps = 0; steps < 3; ++steps) {
            check(f, g);
            g.push_back(1);
        }
    }
    for (int n : {511, 512, 513, 1024, 1025}) {
        Coeffs f = random_poly(n), g = random_poly(n - 1);
        check(f, g);
        check(g, f);
        Coeffs factor = random_poly(n / 3), a, b;
        add_product(a, f, factor);
        add_product(b, g, factor);
        check(a, b);
        for (int i = 0; i < n; ++i) {
            if (i % 16) f[i] = 0;
            if (i % 17 && i < n - 1) g[i] = 0;
        }
        check(f, g);
    }
    for (int len : {1, 15, 16, 17, 64, 129}) {
        Coeffs g = random_poly(512), f = random_poly(256);
        add_product(f, g, random_poly(len));
        check(f, g);
    }
    check(random_poly(2048), random_poly(37));
}
