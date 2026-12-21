#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
template<class T> constexpr T INF = numeric_limits<T>::max() / 4;
#include "../graph/shortest_path/dijkstra.cpp"

void check(int n, const vector<edge<ll>> &edges) {
    vector<vector<edge<ll>>> g(n);
    for (const auto &e : edges) g[e.from].emplace_back(e.to, e.cost);
    vector<vector<ll>> d(n, vector<ll>(n, INF<ll>));
    for (int v = 0; v < n; ++v) d[v][v] = 0;
    for (auto e : edges) d[e.from][e.to] = min(d[e.from][e.to], e.cost);
    for (int k = 0; k < n; ++k) for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
        d[i][j] = min(d[i][j], d[i][k] + d[k][j]);
    for (int s = 0; s < n; ++s) {
        auto result = dijkstra_restore(s, n, edges);
        auto vertices_only = dijkstra_restore(s, g);
        assert(result.dist == d[s] && vertices_only.dist == d[s]);
        for (int t = 0; t < n; ++t) {
            auto path = result.edge_path_to(t);
            auto vertices = result.path_to(t);
            auto adjacent_path = vertices_only.path_to(t);
            if (d[s][t] == INF<ll>) {
                assert(adjacent_path.empty() && vertices_only.parent[t] == -1);
                assert(path.empty() && vertices.empty());
                assert(result.parent[t] == -1 && result.parent_edge[t] == -1);
                continue;
            }
            assert(!adjacent_path.empty() && adjacent_path.size() <= (size_t)n);
            assert(adjacent_path.front() == s && adjacent_path.back() == t);
            for (size_t i = 1; i < adjacent_path.size(); ++i) {
                int u = adjacent_path[i - 1], v = adjacent_path[i];
                assert(vertices_only.parent[v] == u);
                assert(any_of(g[u].begin(), g[u].end(), [&](const auto &e) {
                    return e.to == v && d[s][u] + e.cost == d[s][v];
                }));
            }
            assert(vertices_only.parent[s] == -1);
            assert(path.size() < (size_t)n);
            assert(vertices.size() == path.size() + 1);
            int v = s;
            ll cost = 0;
            for (int i = 0; i < (int)path.size(); ++i) {
                int id = path[i];
                assert(0 <= id && id < (int)edges.size());
                auto e = edges[id];
                assert(e.from == v && vertices[i] == v);
                assert(result.parent[e.to] == v && result.parent_edge[e.to] == id);
                v = e.to;
                cost += e.cost;
            }
            assert(v == t && vertices.back() == t && cost == d[s][t]);
            if (s == t) assert(result.parent[t] == -1 && result.parent_edge[t] == -1);
        }
        assert(vertices_only.path_to(-1).empty() && result.path_to(n).empty());
        assert(result.edge_path_to(-1).empty());
        assert(result.edge_path_to(n).empty());
    }
}

int main() {
    check(1, {});
    check(4, {{0, 0, 0}, {0, 1, 7}, {0, 1, 2}, {0, 1, 2},
              {1, 2, 0}, {2, 1, 0}, {2, 0, 0}});
    vector<edge<ll>> large = {{0, 1, 1}, {1, 2, LLONG_MAX}, {0, 2, INF<ll> - 1},
                              {2, 3, 1}, {2, 4, LLONG_MAX}};
    auto result = dijkstra_restore(0, 5, large);
    assert((result.dist == vector<ll>{0, 1, INF<ll> - 1, INF<ll>, INF<ll>}));
    assert((result.edge_path_to(2) == vector<int>{2}));
    assert(result.edge_path_to(3).empty() && result.edge_path_to(4).empty());
    for (int n = 2; n <= 26; ++n) {
        vector<edge<ll>> edges;
        for (int cost = 8; cost >= 0; --cost) {
            for (int v = 1; v < n; ++v) edges.emplace_back(0, v, cost * n + v % 3);
        }
        for (int v = 1; v + 1 < n; ++v) edges.emplace_back(v, v + 1, 0);
        check(n, edges);
    }
    mt19937 rng(336);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = 1 + rng() % 9;
        vector<edge<ll>> edges;
        for (int m = rng() % 65; m--; )
            edges.emplace_back(rng() % n, rng() % n, rng() % 12);
        check(n, edges);
    }
}
