#define PROBLEM "https://judge.yosupo.jp/problem/scc"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/directed/scc.cpp"

int main() {
    static Scanner sc;
    static Printer pr;
    int n, m;
    sc.read(n, m);
    SCC g(n, m);
    for (int i = 0; i < m; ++i) {
        int u, v;
        sc.read(u, v);
        g.add_edge(u, v);
    }
    int count = g.build(false);
    pr.puts(count);
    auto groups = g.groups();
    for (int c = 0; c < count; ++c) pr.puts(groups[c].size(), groups[c]);
}
