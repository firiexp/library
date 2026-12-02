#define PROBLEM "https://judge.yosupo.jp/problem/log_of_set_power_series"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
constexpr int MOD = 998244353;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/convolution/set_power_series.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    vector<mint> f(1 << n);
    sc.read(f);
    pr.println(set_power_series_log(f));
}
