#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/internal/ntt_base.cpp"

namespace large_mod {
inline constexpr int ntt_mod = 2013265921;
using mint = modint<ntt_mod>;
using NTT = NttPlan<ntt_mod, 31, mint>;
inline NTT ntt;

inline mint ntt_inv_size(int n) { return ntt.inv_size(n); }

inline void ntt_ifft(vector<mint> &a) {
    ntt.transform(a, 1);
    mint z = ntt_inv_size(a.size());
    for (auto &x : a) x *= z;
}

#include "../fps/core/ntt.cpp"

inline vector<mint> product(const vector<mint> &a, const vector<mint> &b, int n) {
    vector<mint> c(n);
    for (int i = 0; i < min(n, int(a.size())); ++i)
        for (int j = 0; j < min(n - i, int(b.size())); ++j) c[i + j] += a[i] * b[j];
    return c;
}

inline void check() {
    for (int i = 0; i <= 256; ++i) {
        mint a = mint(i) * i, root;
        bool ok = ntt_detail::mod_sqrt(a, root);
        assert(ok && root * root == a);
        if (i) assert(!ntt_detail::mod_sqrt(a * 31, root));
    }
    mt19937 rng(31927);
    for (int lead : {0, 2, 11}) {
        poly f(1100);
        for (int i : {0, 1, 18, 255, 300}) f[lead + i] = -1;
        for (int n : {256, 500, 1024}) {
            vector<mint> square = product(f.v, f.v, n);
            assert(f.pow(2, n).v == square);
            assert(f.pow(3, n).v == product(square, f.v, n));
            auto g = poly(square).sqrt(n);
            assert(g.size() == n && product(g.v, g.v, n) == square);
        }
    }
    for (int count : {1, 4, 5, 8, 12, 15, 16, 17, 18, 31, 32, 33, 48, 49, 64, 95, 2}) {
        for (int stride : {1, 3}) {
            poly f(count * stride + 1);
            int n = f.size() + 80;
            for (int i = 1; i <= count; ++i) f[i * stride] = -1;
            assert((f * f).v == product(f.v, f.v, 2 * f.size() - 1));
            poly right(n);
            for (auto &x : right.v) x = -1;
            auto expected = product(f.v, right.v, n);
            expected.erase(expected.begin(), expected.begin() + f.size() - 1);
            assert(middle_product(f, right).v == expected);
            for (int trial = 0; trial < 4; ++trial) {
                for (int i = 0; i <= count; ++i) f[i * stride] = 1 + rng() % (ntt_mod - 1);
                auto g = f.inv(n);
                vector<mint> one(n);
                one[0] = 1;
                assert(product(f.v, g.v, n) == one);
                auto power = f.v;
                for (int j = 0; j < 6; ++j) power = product(power, power, n);
                assert(f.pow(65, n).v == product(power, f.v, n));
                f[0] = 0;
                auto e = f.exp(n);
                assert(e[0] == mint(1));
                vector<mint> df(f.v);
                for (int i = 1; i < f.size(); ++i) df[i] *= mint(i);
                auto h = product(df, e.v, n);
                for (int i = 1; i < n; ++i) assert(h[i] == mint(i) * e[i]);
            }
        }
    }
}
}

int main() {
    large_mod::check();
}
