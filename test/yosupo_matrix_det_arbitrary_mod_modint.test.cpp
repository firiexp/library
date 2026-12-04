#define PROBLEM "https://judge.yosupo.jp/problem/matrix_det_arbitrary_mod"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_arbitrary.cpp"
#include "../math/linear_algebra/matrix_determinant_mod.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, mod;
    in.read(n, mod);
    dynamic_mint::set_mod(mod);
    vector<vector<dynamic_mint>> a(n, vector<dynamic_mint>(n));
    for (auto& row : a) for (auto& x : row) {
        ll value;
        in.read(value);
        x = value;
    }
    out.println(matrix_determinant_mod(a).value());
}
