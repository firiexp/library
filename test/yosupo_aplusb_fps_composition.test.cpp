#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../fps/evaluation/composition.cpp"

inline poly direct_composition(const poly &f, const poly &g, int n) {
    poly result(n);
    for (int i = f.size() - 1; i >= 0; --i) {
        poly next(n);
        for (int a = 0; a < n; ++a) {
            for (int b = 0; b < min(n - a, g.size()); ++b) next[a + b] += result[a] * g[b];
        }
        if (n > 0) next[0] += f[i];
        result = std::move(next);
    }
    return result;
}

inline void check_inverse(const poly &f, int n) {
    poly g = compositional_inverse(f, n);
    poly identity(n);
    if (n > 1) identity[1] = 1;
    assert(g.size() == n);
    assert(direct_composition(f, g, n).v == identity.v);
    assert(direct_composition(g, f, n).v == identity.v);
}

int main() {
    poly high(vector<mint>{0, 0, 0, 1});
    poly inner(vector<mint>{2, 1});
    assert(composition(high, inner, 2).v == vector<mint>({8, 12}));
    assert(composition(high.pre(2), inner, 2).v == vector<mint>({0, 0}));
    inner[0] = 0;
    assert(composition(high, inner, 2).v == composition(high.pre(2), inner, 2).v);
    check_inverse(poly(), 0);
    check_inverse(poly(1), 1);
    check_inverse(poly(vector<mint>{0, 7}), 2);

    mt19937 rng(564);
    for (int n : {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65}) {
        for (int trial = 0; trial < 12; ++trial) {
            poly f(trial == 0 ? 0 : rng() % (2 * n + 5));
            poly g(trial <= 1 ? trial : rng() % (2 * n + 5));
            for (auto &x : f.v) x = rng();
            for (auto &x : g.v) x = rng();
            if (g.size() && trial % 2 == 0) g[0] = 0;
            assert(composition(f, g, n).v == direct_composition(f, g, n).v);

            f.v.resize(max(2, f.size()));
            f[0] = 0;
            f[1] = 1 + rng() % (ntt_mod - 1);
            check_inverse(f, n);
        }
    }

    for (int n : {3, 4, 7, 16, 31, 32, 33, 95, 128, 129, 257}) {
        for (int order : {1, 2, 3, n / 4 + 1, n / 2, n - 1}) {
            if (order >= n) continue;
            poly f(19), g(n);
            for (auto &x : f.v) x = rng();
            g[0] = rng();
            g[order] = 3;
            assert(composition(f, g, n).v == direct_composition(f, g, n).v);
            if (order + 1 < n) g[order + 1] = 5;
            assert(composition(f, g, n).v == direct_composition(f, g, n).v);
            for (int j = order + 1; j < n; ++j) g[j] = rng();
            assert(composition(f, g, n).v == direct_composition(f, g, n).v);
        }
    }
    for (int d = 2; d <= 4096; d *= 2) {
        poly f(d + 1);
        f[1] = 3;
        f[d] = 7;
        auto g = compositional_inverse(f, d + 1);
        assert(g.size() == d + 1 && g[0] == mint(0));
        assert(3 * g[1] == mint(1));
        for (int j = 2; j < d; ++j) assert(!g[j].val);
        assert(3 * g[d] + 7 * g[1].pow(d) == mint(0));
    }
    for (int n : {127, 128, 129, 130, 255, 256, 257, 258, 1025, 4097}) {
        poly f(n + 3), identity(n);
        for (auto &x : f.v) x = rng();
        f[0] = 0;
        f[1] = 1 + rng() % (ntt_mod - 1);
        identity[1] = 1;
        auto g = compositional_inverse(f, n);
        assert(composition(f, g, n).v == identity.v);
        assert(composition(g, f, n).v == identity.v);
    }

    int n = 8193;
    poly f(n);
    f[1] = 7;
    auto linear = compositional_inverse(f, n);
    assert(linear[1] == mint(7).inv());
    for (int i = 2; i < n; ++i) assert(linear[i] == mint(0));
    for (int i = 2; i < n; ++i) f[i] = 3 * f[i - 1];
    auto geometric = compositional_inverse(f, n);
    assert(geometric[0] == mint(0) && geometric[1] == mint(7).inv());
    for (int i = 2; i < n; ++i) assert(7 * geometric[i] == -3 * geometric[i - 1]);

    auto catalan = compositional_inverse(poly(vector<mint>{0, 1, -1}), n);
    assert(catalan[0] == mint(0) && catalan[1] == mint(1));
    for (int i = 1; i + 1 < n; ++i) assert((i + 1) * catalan[i + 1] == (4 * i - 2) * catalan[i]);
}
