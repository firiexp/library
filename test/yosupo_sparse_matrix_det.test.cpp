#define PROBLEM "https://judge.yosupo.jp/problem/sparse_matrix_det"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
using uint = unsigned;
constexpr int MOD = 998244353;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/linear_algebra/sparse_matrix_determinant.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    SparseMatrix<mint> a(n);
    for (int k = 0; k < m; ++k) {
        int i, j, value;
        sc.read(i, j, value);
        a[i].emplace_back(j, value);
    }
    pr.println(sparse_matrix_determinant(a).val);
}
