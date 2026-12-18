#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
using uint = unsigned;
#include "../math/linear_algebra/sparse_matrix_power.cpp"
#include "../math/linear_algebra/matrix.cpp"

int main() {
    SparseMatrix<mint> a{{{0, 2}}, {{1, 3}}};
    vector<mint> v{1, 1};
    int calls = 0;
    auto failed = wiedemann_detail::checked_power(a, 3, v, [&] {
        ++calls;
        return vector<mint>{-2, 1};
    });
    assert(!failed && calls == 8);
    calls = 0;
    auto recovered = wiedemann_detail::checked_power(a, 3, v, [&] {
        ++calls;
        return calls == 8 ? vector<mint>{6, -5, 1} : vector<mint>{1};
    });
    assert(calls == 8 && recovered && *recovered == vector<mint>({8, 27}));

    mt19937_64 rng(812);
    for (int n = 0; n <= 16; ++n) {
        for (int trial = 0; trial < 40; ++trial) {
            matrix<SemiRing<mint>> dense(n);
            SparseMatrix<mint> sparse(n);
            vector<mint> x(n);
            for (int i = 0; i < n; ++i) {
                if (trial != 0) x[i] = rng() % ntt_mod;
                if (trial == 1 || (trial % 2 == 0 && i == 0)) continue;
                for (int j : {i, i, int(rng() % n)}) {
                    mint value = rng() % ntt_mod;
                    sparse[i].emplace_back(j, value);
                    dense[i][j] += value;
                }
            }
            for (ll k : {0LL, 1LL, 20LL, 1000000000000000000LL, LLONG_MAX}) {
                auto y = sparse_matrix_pow_apply(sparse, k, x, rng());
                assert(y && *y == dense.pow_apply(k, x));
            }
        }
    }
}
