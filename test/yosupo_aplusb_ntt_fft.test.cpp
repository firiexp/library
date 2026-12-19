#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr int MOD = 1000000007;

#include "../fps/core/poly_gcd.cpp"
#include "../fps/core/fft.cpp"
#include "../fps/core/ntt.cpp"
#include "../fps/core/fft.cpp"

int main() {
    using A = ArbitraryModPoly::mint;
    static_assert(A::get_mod() == MOD && mint::get_mod() == 998244353);
    poly f(vector<mint>(257, -1));
    ArbitraryModPoly g(vector<A>(257, -1));
    auto x = f * f;
    auto y = g * g;
    for (int i = 0; i < 513; ++i) {
        int c = min(i + 1, 513 - i);
        assert(x[i] == mint(c) && y[i] == A(c));
    }
    assert(f[0].val == 998244352 && g[0].val == MOD - 1);
    assert((f * f.inv()).pre(257).v == poly(vector<mint>{1}).pre(257).v);
    assert((g * g.inv()).pre(257).v == ArbitraryModPoly(vector<A>{1}).pre(257).v);
}
