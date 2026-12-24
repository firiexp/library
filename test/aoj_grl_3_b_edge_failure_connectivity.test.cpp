#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_3_B"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/connectivity/edge_failure_connectivity.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    EdgeFailureConnectivity graph(n);
    vector<pair<int, int>> edges(m);
    for (auto &[u, v] : edges) {
        in.read(u, v);
        graph.add_edge(u, v);
    }
    graph.build();
    vector<pair<int, int>> bridges;
    for (int id = 0; id < m; ++id) {
        auto [u, v] = edges[id];
        if (!graph.connected_without_edge(u, v, id)) bridges.push_back(minmax(u, v));
    }
    sort(bridges.begin(), bridges.end());
    for (auto [u, v] : bridges) out.puts(u, v);
}
