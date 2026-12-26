#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/core/ntt.cpp"
#include "../fps/evaluation/sample_point_shift.cpp"
#include "../fps/evaluation/sample_point_eval.cpp"

int main() {
    mt19937 rng(392);
    for (int n : {0, 1, 2, 15, 16, 17, 48, 49, 64, 65, 129}) {
        poly f(n);
        for (auto& coeff : f.v) coeff = rng() % ntt_mod;
        vector<mint> ys(n);
        for (int i = 0; i < n; ++i) ys[i] = f.eval(i);
        for (int c : {0, max(0, n - 1), n, n + 7, ntt_mod - 40, ntt_mod - 1}) {
            for (int m : {0, 1, 2, 3, 63, 64, 65, 127, 128, 129, 257}) {
                auto values = sample_point_shift(ys, c, m);
                assert((int)values.size() == m);
                for (int i = 0; i < m; ++i) assert(values[i] == f.eval(c + i));
            }
        }
    }
    for (auto [n, m] : vector<pair<int, int>>{
            {17, 4103}, {512, 3584}, {512, 3586}, {511, 3}, {511, 512},
            {4095, 40}, {4096, 65}, {4097, 40}, {4591, 3}, {5001, 2}, {8193, 129}}) {
        vector<mint> ys(n);
        for (auto& v : ys) v = rng() % ntt_mod;
        for (int c : {n - 1, n, ntt_mod - m, ntt_mod - m / 2}) {
            auto values = sample_point_shift(ys, c, m);
            assert((int)values.size() == m);
            for (int i = 0; i < m; ++i) {
                assert(values[i] == sample_point_eval(ys, mint(c + i)));
            }
        }
    }
    for (int n : {16, 257, 4096, 4097, 5121}) {
        vector<mint> ys(n);
        for (auto& v : ys) v = rng() % ntt_mod;
        auto moved = sample_point_shift(ys, n + 3);
        auto restored = sample_point_shift(moved, -n - 3);
        assert(restored == ys);
    }
}
