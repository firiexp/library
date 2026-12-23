#define PROBLEM "https://judge.yosupo.jp/problem/min_plus_convolution_convex_arbitrary"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../dp/monotone_minima.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<long long> a(n), b(m);
    for (auto& x : a) sc.read(x);
    for (auto& x : b) sc.read(x);
    auto argmin = monotone_minima(n + m - 1, m, [&](int k, int i, int j) {
        if (j > k || k - j >= n) return false;
        if (k - i >= n) return true;
        return a[k - j] + b[j] < a[k - i] + b[i];
    });
    for (int k = 0; k < n + m - 1; ++k) {
        int i = argmin[k];
        pr.print(a[k - i] + b[i]);
        pr.print(k + 1 == n + m - 1 ? '\n' : ' ');
    }
}
