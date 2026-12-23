#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/evaluation/multipoint_evaluation_geometric.cpp"

void check(const poly& f, mint a, mint r, int m) {
    auto original = f.v;
    auto result = multipoint_evaluation_geometric(f, a, r, m);
    assert((int)result.size() == m && f.v == original);
    for (int j = 0; j < m; ++j) {
        mint expected = 0, power = 1;
        for (auto c : f.v) {
            expected += c * power;
            power *= a;
        }
        assert(result[j] == expected);
        a *= r;
    }
}

void self_check() {
    mt19937 rng(161);
    vector<int> sizes = {0, 1, 2, 31, 32, 33, 63, 64, 65, 127, 128, 129};
    vector<mint> ratios = {0, 1, -1, mint(3).pow((ntt_mod - 1) / 4), 3};
    for (int n : sizes) for (int m : sizes) {
        poly f(n);
        for (auto& c : f.v) c = rng() % ntt_mod;
        for (auto r : ratios) {
            check(f, mint(0), r, m);
            check(f, mint(7), r, m);
        }
        fill(f.v.begin(), f.v.end(), mint(0));
        check(f, mint(3), mint(5), m);
    }
    for (int n : {5, 6, 7, 8, 31, 32, 33, 64, 65}) {
        int len = 1;
        while (len < 8 * n) len *= 2;
        int width = len - n + 1;
        for (int m : {len, len + 1, 2 * width - 1, 2 * width, 2 * width + 1}) {
            poly f(n), g(m);
            for (auto& c : f.v) c = rng() % ntt_mod;
            for (auto& c : g.v) c = rng() % ntt_mod;
            check(f, mint(7), mint(3), m);
            check(g, mint(7), mint(3), n);
            check(g, mint(11), mint(-1), n);
        }
    }
    for (int d : {0, 1, 2, 32, 64, 127, 128, 129}) {
        poly f(257);
        for (auto& c : f.v) c = rng() % ntt_mod;
        check(f, mint(6), mint(11), 256 + d);
        check(f, mint(3), mint(3).pow((ntt_mod - 1) / 7), 256 + d);
    }
    for (int tc = 0; tc < 1000; ++tc) {
        int n = rng() % 160, m = rng() % 160;
        poly f(n);
        for (auto& c : f.v) c = rng() % ntt_mod;
        check(f, mint(rng() % ntt_mod), mint(rng() % ntt_mod), m);
    }
}

int main() {
    self_check();
}
