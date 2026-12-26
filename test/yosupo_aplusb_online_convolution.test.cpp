#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../fps/core/ntt.cpp"
#include "../fps/core/online_convolution.cpp"

void check_products(mt19937 &rng) {
    const int n = 1025;
    vector<mint> a(n);
    for (auto &x : a) x = rng();
    for (int m : {0, 1, 2, 31, 32, 33, 63, 64, 65, 127, 128, 129, 513, n, n + 73}) {
        vector<mint> b(m);
        for (auto &y : b) y = rng();
        OnlineConvolution online;
        SemiOnlineConvolution semi(b);
        for (int k = 0; k < n; ++k) {
            mint expected = 0;
            for (int j = 0; j <= k && j < m; ++j) expected += a[k - j] * b[j];
            mint full = online.next(a[k], k < m ? b[k] : mint(0));
            mint fixed = semi.next(a[k]);
            assert(full == expected && fixed == expected);
        }
    }
}

void check_blocks(mt19937 &rng) {
    int n = (1 << 15) + 33;
    OnlineConvolution online;
    SemiOnlineConvolution semi(vector<mint>(4097, -1));
    for (int i = 1; i <= n; ++i) {
        mint full = online.next(-1, -1);
        mint fixed = semi.next(-1);
        assert(full == mint(i));
        assert(fixed == mint(min(i, 4097)));
    }
    poly a(n), b(n);
    for (auto &x : a.v) x = rng();
    for (auto &x : b.v) x = rng();
    auto expected = a * b;
    OnlineConvolution both;
    SemiOnlineConvolution one(b.v);
    for (int i = 0; i < n; ++i) {
        mint full = both.next(a[i], b[i]);
        mint fixed = one.next(a[i]);
        assert(full == expected[i] && fixed == expected[i]);
    }
}

void check_nonlinear_dp() {
    const int n = 1500;
    vector<mint> dp(n + 1);
    dp[1] = 3;
    for (int i = 2; i <= n; ++i) {
        mint sum = 0;
        for (int j = 1; j < i; ++j) sum += dp[j] * dp[i - j];
        dp[i] = sum * sum + mint(i);
    }
    OnlineConvolution conv;
    mint value = 3;
    for (int i = 2; i <= n; ++i) {
        mint sum = conv.next(value, value);
        value = sum * sum + mint(i);
        assert(value == dp[i]);
    }
}

void check_catalan() {
    OnlineConvolution conv;
    mint value = 1, expected = 1;
    for (int i = 0; i < 4097; ++i) {
        value = conv.next(value, value);
        expected *= mint(4 * i + 2) / mint(i + 2);
        assert(value == expected);
    }
}

void check_fps(mt19937 &rng) {
    const int n = 2049;
    poly f(n);
    for (auto &x : f.v) x = rng();
    f[0] = 7;
    auto inverse = f.inv(n);
    vector<mint> tail(f.v.begin() + 1, f.v.end());
    SemiOnlineConvolution inv_conv(tail);
    mint inv_constant = f[0].inv(), coefficient = inv_constant;
    for (int i = 1; i < n; ++i) {
        coefficient = -inv_constant * inv_conv.next(coefficient);
        assert(coefficient == inverse[i]);
    }

    f[0] = 0;
    auto exponential = f.exp(n);
    SemiOnlineConvolution exp_conv(f.diff().v);
    coefficient = 1;
    for (int i = 1; i < n; ++i) {
        coefficient = exp_conv.next(coefficient) / mint(i);
        assert(coefficient == exponential[i]);
    }
}

int main() {
    mt19937 rng(565);
    check_products(rng);
    check_blocks(rng);
    check_nonlinear_dp();
    check_catalan();
    check_fps(rng);
}
