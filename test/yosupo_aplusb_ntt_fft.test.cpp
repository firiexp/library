#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr unsigned MOD = 1U << 31;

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
    mt19937 rng(537);
    for (int n : {1, 128, 129, 385, 1025}) {
        ArbitraryModPoly a(n);
        for (auto& t : a.v) t = rng();
        a[0] = -1;
        vector<A> expected(1025);
        expected[0] = -1;
        for (int i = 1; i < (int)expected.size(); ++i) {
            for (int j = 1; j <= i && j < n; ++j) expected[i] += a[j] * expected[i - j];
        }
        assert(a.inv(1025).v == expected);
    }
    for (int c : {2, -1}) {
        ArbitraryModPoly a(259);
        for (auto& t : a.v) t = rng();
        a[0] = 0;
        a[1] = c;
        vector<A> power(a.size());
        power[0] = 1;
        for (int k = 1; k <= 63; ++k) {
            vector<A> next(a.size());
            for (int i = 0; i < a.size(); ++i)
                for (int j = 0; j < a.size() - i; ++j) next[i + j] += power[i] * a[j];
            power.swap(next);
        }
        assert(a.pow(63).v == power);
    }
}
