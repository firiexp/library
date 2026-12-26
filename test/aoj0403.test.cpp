#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/challenges/sources/PCK/Final/0403"
#include <cassert>
#include <algorithm>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/spanning_tree/manhattanmst.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    vector<int> xs(n), ys(n);
    for (int i = 0; i < n; ++i) {
        int x, y;
        sc.read(x, y);
        xs[i] = x+y, ys[i] = x-y;
    }
    pr.puts(manhattan_mst_tree(xs, ys).first / 2);
    return 0;
}
