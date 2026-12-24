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
    for (int n : {0, 1, 4, 15, 16, 17, 31, 32, 33, 255, 257}) {
        auto values = [](int) { return pair{mint(-1), mint(-1)}; };
        mint sum = wiedemann_detail::dot<mint>(n, values);
        auto small = wiedemann_detail::dot<int>(n, [](int) { return pair{2, 3}; });
        assert(sum == n && small == 6 * n);
    }
    for (int n : {63, 64, 65, 255, 256, 257, 397}) {
        for (int width : {1, 15, 16, 17, 32, 33}) {
            SparseMatrix<mint> s(n);
            vector<mint> x(n);
            for (int i = 0; i < n; ++i) {
                x[i] = i % 3 ? mint(-1) : mint(i);
                s[i].assign(width, {(i + 1) % n, -1});
            }
            for (ll k : {2LL * n, 2LL * n + 1, LLONG_MAX}) {
                auto y = sparse_matrix_pow_apply(s, k, x, 7);
                assert(y && y->size() == x.size());
                mint factor = mint(-width).pow(k);
                for (int i = 0; i < n; ++i) assert((*y)[i] == factor * x[(k % n + i) % n]);
            }
        }
    }
    for (int degree : {1, 16, 47, 63, 64, 65, 300}) {
        int n = 300;
        SparseMatrix<mint> s(n);
        vector<mint> x(n);
        for (int i = 0; i < n; ++i) {
            x[i] = mint(3 * i + 1);
            s[i].emplace_back(i, i % degree);
        }
        auto y = sparse_matrix_pow_apply(s, LLONG_MAX, x, 97);
        assert(y && y->size() == x.size());
        for (int i = 0; i < n; ++i) assert((*y)[i] == mint(i % degree).pow(LLONG_MAX) * x[i]);
    }
    for (int degree : {15, 16, 17, 31, 32, 33, 65, 128}) {
        SparseMatrix<mint> id(3);
        for (int i = 0; i < 3; ++i) id[i].emplace_back(i, 1);
        vector<mint> x(3, -1);
        auto y = wiedemann_detail::checked_power(id, LLONG_MAX, x, [&] {
            vector<mint> f(degree, -1);
            f.push_back(degree);
            return f;
        });
        assert(y && *y == x);
    }
    {
        int n = 301;
        SparseMatrix<mint> shift(n);
        for (int i = 1; i < n; ++i) shift[i].emplace_back(i-1, 1);
        vector<mint> x(n);
        x[0] = 7;
        for (ll k : {0LL, 1LL, 128LL, 300LL, 301LL, 603LL, LLONG_MAX}) {
            auto y = sparse_matrix_pow_apply(shift, k, x, 8);
            assert(y && y->size() == x.size());
            for (int i = 0; i < n; ++i) assert((*y)[i] == (i == k ? 7 : 0));
        }
    }
}
