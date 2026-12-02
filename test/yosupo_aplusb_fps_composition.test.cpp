#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../fps/evaluation/composition.cpp"

poly direct_composition(const poly &f, const poly &g, int n) {
    poly result(n);
    for (int i = f.size() - 1; i >= 0; --i) {
        poly next(n);
        for (int a = 0; a < n; ++a) {
            for (int b = 0; b < min(n - a, g.size()); ++b) next[a + b] += result[a] * g[b];
        }
        if (n > 0) next[0] += f[i];
        result = move(next);
    }
    return result;
}

void check_inverse(const poly &f, int n) {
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
}
