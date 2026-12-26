#define PROBLEM "https://judge.yosupo.jp/problem/discrete_logarithm_fixed_mod"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/discrete_logarithm_table.cpp"

int main() {
    Scanner sc;
    Printer pr;
    ll p, g;
    int n;
    sc.read(p, g, n);
    ll width = min(1LL << 23, (ll)sqrt((long double)p * n));
    const DiscreteLogarithmTable table(g, p, width);
    while (n--) {
        ll y;
        sc.read(y);
        pr.puts(table.log(y));
    }
}
