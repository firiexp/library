#define PROBLEM "https://judge.yosupo.jp/problem/inv_of_polynomials"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../fps/core/poly_gcd.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    poly f(n), g(m);
    in.read(f.v, g.v);
    auto inverse = poly_inv_mod(move(f), move(g));
    if (inverse) {
        out.println(inverse->size());
        out.println(inverse->v);
    } else {
        out.println(-1);
    }
}
