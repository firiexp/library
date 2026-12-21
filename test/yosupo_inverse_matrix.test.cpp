#define PROBLEM "https://judge.yosupo.jp/problem/inverse_matrix"

#include <algorithm>
#include <cassert>
#include <vector>
using namespace std;

static const int MOD = 998244353;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/linear_algebra/inverse_matrix.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    vector<vector<mint>> A(n, vector<mint>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int x;
            sc.read(x);
            A[i][j] = x;
        }
    }

    auto B = inverse_matrix(A);
    if (B.empty()) {
        pr.puts(-1);
        return 0;
    }
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            pr.print(B[i][j].val);
            pr.print(j + 1 == n ? '\n' : ' ');
        }
    }
    return 0;
}
