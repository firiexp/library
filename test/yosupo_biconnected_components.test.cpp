#define PROBLEM "https://judge.yosupo.jp/problem/biconnected_components"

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
#include "../graph/connectivity/biconnected_components.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    BiconnectedComponents g(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        sc.read(u, v);
        g.add_edge(u, v);
    }
    int count = g.build(false);
    pr.puts(count);
    for (int i = 0; i < count; ++i) {
        const auto &vertices = g.component_vertices(i);
        pr.puts(vertices.size(), vertices);
    }
}
