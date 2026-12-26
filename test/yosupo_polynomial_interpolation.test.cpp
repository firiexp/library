#define PROBLEM "https://judge.yosupo.jp/problem/polynomial_interpolation"

#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../fps/evaluation/polynomial_interpolation.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    vector<mint> xs(n), ys(n);
    for (int i = 0; i < n; ++i) {
        int x;
        in.read(x);
        xs[i] = x;
    }
    for (int i = 0; i < n; ++i) {
        int y;
        in.read(y);
        ys[i] = y;
    }
    poly f = polynomial_interpolation(xs, ys);
    for (int i = 0; i < n; ++i) {
        if (i) out.print(' ');
        out.print(f[i].val);
    }
    out.puts();
    return 0;
}
