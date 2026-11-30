#define PROBLEM "https://judge.yosupo.jp/problem/bitwise_and_convolution"

#include <bits/stdc++.h>

static const int MOD = 998244353;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/convolution/or_convolution.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    int m = 1 << n;
    int full = m - 1;
    vector<mint> a(m), b(m);
    for (int i = 0; i < m; ++i) {
        int x;
        sc.read(x);
        a[full ^ i] = x;
    }
    for (int i = 0; i < m; ++i) {
        int x;
        sc.read(x);
        b[full ^ i] = x;
    }
    auto c = or_convolution(a, b);
    for (int i = 0; i < m; ++i) {
        if (i) pr.print(' ');
        pr.print(c[full ^ i].val);
    }
    pr.println();
    return 0;
}
