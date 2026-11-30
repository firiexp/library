#define PROBLEM "https://judge.yosupo.jp/problem/bipartite_edge_coloring"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/matching/bipartite_edge_coloring.cpp"

int main() {
    Scanner in;
    Printer out;
    int l, r, m;
    in.read(l, r, m);
    vector<pair<int, int>> edges(m);
    for (auto &[u, v] : edges) in.read(u, v);
    auto [count, colors] = bipartite_edge_coloring(l, r, edges);
    out.println(count);
    for (int c : colors) out.println(c);
}
