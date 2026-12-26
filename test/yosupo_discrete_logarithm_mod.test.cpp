#define PROBLEM "https://judge.yosupo.jp/problem/discrete_logarithm_mod"

#include <bits/stdc++.h>
using namespace std;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular_equation/discrete_logarithm.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int t;
    sc.read(t);
    while (t--) {
        long long x, y, mod;
        sc.read(x, y, mod);
        pr.puts(discrete_logarithm(x, y, mod));
    }
    return 0;
}
