#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_1000000007"

#include <bits/stdc++.h>

static const int MOD = 1000000007;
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
#include "../fps/core/fft.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n, m;
    sc.read(n, m);
    ArbitraryModPoly a(n), b(m);
    for (int i = 0; i < n; ++i) {
        int x;
        sc.read(x);
        a[i] = x;
    }
    for (int i = 0; i < m; ++i) {
        int x;
        sc.read(x);
        b[i] = x;
    }
    a *= b;
    for (int i = 0; i < n + m - 1; ++i) {
        if (i) pr.print(' ');
        pr.print(a[i].val);
    }
    pr.puts();
    return 0;
}
