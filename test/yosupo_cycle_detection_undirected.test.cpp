#define PROBLEM "https://judge.yosupo.jp/problem/cycle_detection_undirected"

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/basic/cycle_detection_undirected.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<pair<int, int>> edges(m);
    for (int i = 0; i < m; ++i) {
        sc.read(edges[i].first, edges[i].second);
    }
    auto res = cycle_detection_undirected(edges, n);
    if (res.vertices.empty()) {
        pr.puts(-1);
        return 0;
    }
    int l = res.vertices.size();
    pr.puts(l);
    for (int i = 0; i < l; ++i) {
        if (i) pr.print(' ');
        pr.print(res.vertices[i]);
    }
    pr.puts();
    for (int i = 0; i < l; ++i) {
        if (i) pr.print(' ');
        pr.print(res.edge_ids[i]);
    }
    pr.puts();
    return 0;
}
