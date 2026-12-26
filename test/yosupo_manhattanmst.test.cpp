#define PROBLEM "https://judge.yosupo.jp/problem/manhattanmst"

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
    for (int i = 0; i < n; ++i) sc.read(xs[i], ys[i]);

    auto [total, used] = manhattan_mst_tree(xs, ys);
    pr.puts(total);
    for (auto [u, v] : used) pr.puts(u, v);
    return 0;
}
