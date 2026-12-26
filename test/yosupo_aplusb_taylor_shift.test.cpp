#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/evaluation/taylor_shift.cpp"

int main() {
    mt19937 rng(13579);
    for (int n : {0, 1, 2, 3, 47, 48, 49, 50, 63, 64, 65, 66, 127, 128, 129, 130, 257, 513}) {
        poly f(n);
        assert(taylor_shift(f, 5).v == f.v);
        for (int active : {n, n / 2}) {
            for (int i = 0; i < n; ++i) f[i] = i < active ? rng() % ntt_mod : 0;
            for (mint c : {mint(0), mint(1), mint(-1), mint(rng())}) {
                vector<mint> choose(n + 1), power(n + 1), want(n);
                choose[0] = power[0] = 1;
                for (int i = 0; i < n; ++i) {
                    for (int j = 0; j <= i; ++j) want[j] += f[i] * choose[j] * power[i - j];
                    for (int j = i + 1; j > 0; --j) choose[j] += choose[j - 1];
                    power[i + 1] = power[i] * c;
                }
                poly g = taylor_shift(f, c);
                assert(g.v == want);
                assert(taylor_shift(std::move(g), -c).v == f.v);
            }
        }
    }
    for (int n : {16384, 16385, 16386}) {
        poly f(n);
        for (auto &a : f.v) a = rng();
        poly g = taylor_shift(f, 12345);
        assert(g.size() == n && g[n - 1] == f[n - 1]);
        assert(taylor_shift(std::move(g), -12345).v == f.v);
    }
}
