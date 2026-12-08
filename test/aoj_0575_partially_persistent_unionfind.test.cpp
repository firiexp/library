#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/0575"

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max();

#include "../datastructure/unionfind/partially_persistent_unionfind.cpp"
#include "../graph/shortest_path/dijkstra.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m, k, q;
    in.read(n, m, k, q);
    vector<vector<edge<int>>> graph(n);
    vector<edge<int>> roads;
    for (int i = 0; i < m; ++i) {
        int u, v, length;
        in.read(u, v, length);
        --u;
        --v;
        graph[u].emplace_back(v, length);
        graph[v].emplace_back(u, length);
        roads.emplace_back(u, v, length);
    }
    vector<int> initial(n, INF<int>);
    for (int i = 0; i < k; ++i) {
        int v;
        in.read(v);
        initial[v - 1] = 0;
    }
    auto dist = dijkstra_from_distances(move(initial), graph);
    for (auto& e : roads) e.cost = min(dist[e.from], dist[e.to]);
    sort(roads.begin(), roads.end(), [](const auto& a, const auto& b) {
        return a.cost > b.cost;
    });
    PartiallyPersistentUnionFind uf(n);
    for (const auto& e : roads) uf.unite(e.from, e.to);
    for (int i = 0; i < q; ++i) {
        int u, v;
        in.read(u, v);
        int t = uf.same_time(u - 1, v - 1);
        out.println(roads[t - 1].cost);
    }
}
