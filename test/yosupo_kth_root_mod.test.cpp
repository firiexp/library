#define PROBLEM "https://judge.yosupo.jp/problem/kth_root_mod"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular_equation/kth_root_mod.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int t;
    in.read(t);
    while (t--) {
        ll k, y, p;
        in.read(k, y, p);
        out.println(kth_root_mod(k, y, p));
    }
}
