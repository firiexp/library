#define PROBLEM "https://judge.yosupo.jp/problem/three_edge_connected_components"

#include <bits/stdc++.h>
using namespace std;

#include "../graph/connectivity/three_edge_connected_components.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<pair<int, int>> edges(m);
    for (auto &[u, v] : edges) sc.read(u, v);
    auto result = three_edge_connected_components(n, edges);
    pr.println(result.groups.size());
    for (const auto &group : result.groups) pr.println(group.size(), group);
}
