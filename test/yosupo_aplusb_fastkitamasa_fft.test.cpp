#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr int MOD = 1000000007;

#include "../util/basic/fastio.cpp"
#include "../fps/core/fft.cpp"
#include "../fps/recurrence/fastkitamasa.cpp"
namespace fastkitamasa_test {
using poly = ArbitraryModPoly;
using mint = ArbitraryModPoly::mint;
}
#include "fastkitamasa_self_check.cpp"

int main() {
    fastkitamasa_test::self_check();
    mt19937 rng(551);
    for (int d : {127, 128, 129, 257}) {
        using mint = ArbitraryModPoly::mint;
        vector<mint> f(d + 1);
        for (auto &x : f) x = rng() % MOD;
        f[d] = 3;
        const FastKitamasa solver{ArbitraryModPoly(f)};
        auto copy = solver;
        const ArbitraryModPoly p(vector<mint>(d, 1));
        assert(copy.multiply_mod(p, p).v == fastkitamasa_test::multiply(p.v, p.v, f));
        copy = FastKitamasa(ArbitraryModPoly(vector<mint>{-2, 1}));
        assert(copy.kitamasa(d)[0] == mint(2).pow(d));
        for (ll n : {1LL * d, 2LL * d - 1, 8LL * d, LLONG_MAX})
            assert(solver.kitamasa(n).v == fastkitamasa_test::power(f, n));
    }
}
