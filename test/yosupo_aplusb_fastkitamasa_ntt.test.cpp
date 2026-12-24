#define STANDALONE

#include <memory>
#include <mutex>
#include "../fps/recurrence/fastkitamasa.cpp"
#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../fps/core/ntt.cpp"
#include "../fps/recurrence/fastkitamasa.cpp"
#include "fastkitamasa_self_check.cpp"

int main() {
    fastkitamasa_test::self_check();
    mt19937 rng(698);
    for (int d : {47, 48, 49, 50, 63, 64, 65, 96, 127, 128, 129}) {
        int length = 1;
        while (length < d) length <<= 1;
        mint root = mint(ntt_root).pow((ntt_mod - 1) / (2 * length));
        for (int tc = 0; tc < 3; ++tc) {
            poly f(d + 1);
            for (auto &x : f.v) x = rng() % ntt_mod;
            f[d] = 3;
            if (tc == 1) f[0] -= f.eval(root);
            if (tc == 2) f[0] = 0;
            const FastKitamasa solver(f);
            const auto copy = solver;
            assert(solver.kitamasa(d - 1).v == fastkitamasa_test::power(f.v, d - 1));
            assert(copy.kitamasa(d).v == fastkitamasa_test::power(f.v, d));
            for (ll n : {2LL * d - 1, 4LL * d, 128LL * d - 1, 128LL * d, 128LL * d + 1, LLONG_MAX})
                assert(solver.kitamasa(n).v == fastkitamasa_test::power(f.v, n));
        }
    }
    for (int d : {255, 256, 257, 2047, 2048, 2049, 16384}) {
        for (int c : {-1, 0, 1, 7}) {
            poly f(d + 1);
            f[d] = 5;
            f[0] = -5 * c;
            const FastKitamasa solver(f);
            for (ll n : {1LL * d - 1, 1LL * d, 2LL * d - 1, 256LL * d, LLONG_MAX}) {
                poly expected(d);
                expected[n % d] = mint(c).pow(n / d);
                assert(solver.kitamasa(n).v == expected.v);
            }
        }
    }
}
