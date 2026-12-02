#define PROBLEM "https://judge.yosupo.jp/problem/compositional_inverse_of_formal_power_series_large"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../fps/evaluation/composition.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    poly f(n);
    in.read(f.v);
    out.println(compositional_inverse(f, n).v);
}
