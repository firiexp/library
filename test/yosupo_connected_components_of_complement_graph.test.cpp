#define PROBLEM "https://judge.yosupo.jp/problem/connected_components_of_complement_graph"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/connectivity/complement_components.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<pair<int, int>> edges;
    edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        int u, v;
        sc.read(u, v);
        edges.emplace_back(u, v);
    }
    auto components = complement_components(n, edges);
    pr.puts(components.size());
    for (const auto &component : components) {
        pr.print(component.size());
        for (int v : component) {
            pr.print(' ');
            pr.print(v);
        }
        pr.print('\n');
    }
}
