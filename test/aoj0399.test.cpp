#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=0399"

#include <bits/stdc++.h>
using namespace std;
static const int MOD = 1000000007;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/linear_algebra/squarematrix.cpp"

int main() {
    static Scanner sc;
    static Printer pr;
    int n, m;
    ll d;
    sc.read(n, m, d);
    using Mat = SquareMatrix<SemiRing<mint>, 101>;
    Mat a;
    Mat::ar x{};
    a[0][0] = 1;
    for (int i = 0; i < n; ++i) {
        int value;
        sc.read(value);
        x[i + 1] = value;
        a[i + 1][(i + n - 1) % n + 1] = 1;
    }
    for (int i = 0; i < n; ++i) {
        int value;
        sc.read(value);
        a[i + 1][0] = value;
    }
    for (int i = 0; i < m; ++i) {
        int value;
        sc.read(value);
        x[n + i + 1] = value;
        a[n + i + 1][(i + m - 1) % m + n + 1] = 1;
    }
    a[n + 1][n] = 1;
    pr.puts((x * a.pow(d, n + m + 1))[0]);
}
