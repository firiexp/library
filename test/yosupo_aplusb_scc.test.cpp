#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/directed/SCC.cpp"

void check(SCC &g, int n, const vector<pair<int, int>> &edges) {
    int components = g.build(false);
    auto initial_cmp = g.cmp, initial_sz = g.sz;
    assert(g.G_out.empty());
    int k = g.build();
    assert(k == components && g.cmp == initial_cmp && g.sz == initial_sz);
    assert(int(g.cmp.size()) == n && int(g.sz.size()) == k);
    assert(int(g.G_out.size()) == k);
    vector<vector<bool>> reachable(n, vector<bool>(n));
    for (int v = 0; v < n; ++v) reachable[v][v] = true;
    for (auto [u, v] : edges) reachable[u][v] = true;
    for (int w = 0; w < n; ++w)
        for (int u = 0; u < n; ++u)
            for (int v = 0; v < n; ++v)
                reachable[u][v] = reachable[u][v] || (reachable[u][w] && reachable[w][v]);
    vector<int> sizes(k);
    vector<vector<int>> expected_groups(k);
    for (int u = 0; u < n; ++u) {
        assert(0 <= g[u] && g[u] < k);
        ++sizes[g[u]];
        expected_groups[g[u]].push_back(u);
        for (int v = 0; v < n; ++v)
            assert((g[u] == g[v]) == (reachable[u][v] && reachable[v][u]));
    }
    vector<vector<int>> adj(n);
    for (auto [u, v] : edges) adj[u].push_back(v);
    vector<int> visited(n), finished;
    auto dfs = [&](auto &&self, int v) -> void {
        visited[v] = 1;
        for (int u : adj[v]) if (!visited[u]) self(self, u);
        finished.push_back(v);
    };
    for (int v = 0; v < n; ++v) if (!visited[v]) dfs(dfs, v);
    assert(g.vs == finished && g.used == visited);
    assert(g.sz == sizes);
    for (int size : sizes) assert(size > 0);
    vector<set<int>> dag(k);
    for (auto [u, v] : edges) {
        if (g[u] == g[v]) continue;
        assert(g[u] < g[v]);
        dag[g[u]].insert(g[v]);
    }
    for (int c = 0; c < k; ++c)
        assert(g.G_out[c] == vector<int>(dag[c].begin(), dag[c].end()));
    auto cmp = g.cmp;
    auto out = g.G_out;
    for (bool build_dag : {false, false, true, true, false}) {
        int count = g.build(build_dag);
        assert(count == k);
        assert(g.cmp == cmp && g.sz == sizes);
        assert(as_const(g).groups() == expected_groups);
        if (build_dag) assert(g.G_out == out);
        else assert(g.G_out.empty());
    }
}

void check_scc() {
    SCC empty;
    check(empty, 0, {});
    mt19937 rng(20261006);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = rng() % 13;
        SCC g(n);
        vector<pair<int, int>> edges;
        check(g, n, edges);
        if (n == 0) continue;
        for (int phase = 0; phase < 3; ++phase) {
            int m = rng() % (n * n + 1);
            for (int i = 0; i < m; ++i) {
                int u = rng() % n, v = rng() % n;
                g.add_edge(u, v);
                edges.emplace_back(u, v);
                if (i % 3 == 0) {
                    g.add_edge(u, v);
                    edges.emplace_back(u, v);
                }
            }
            check(g, n, edges);
        }
    }
    int n = 20000;
    SCC fanout(n), single(n);
    for (int v = 0; v < n; ++v) {
        single.add_edge(0, v);
        single.add_edge(v, 0);
        for (int repeat = 0; repeat < 10; ++repeat) fanout.add_edge(0, v);
    }
    assert(fanout.build() == n);
    vector<int> expected(n - 1);
    iota(expected.begin(), expected.end(), 1);
    assert(fanout[0] == 0 && fanout.G_out[0] == expected);
    for (int c = 1; c < n; ++c) assert(fanout.G_out[c].empty());
    assert(single.build() == 1 && single.sz == vector<int>{n});
    assert(single.G_out == vector<vector<int>>(1));
    auto cmp = fanout.cmp, sizes = fanout.sz;
    assert(fanout.build(false) == n);
    assert(fanout.cmp == cmp && fanout.sz == sizes && fanout.G_out.empty());
    assert(fanout.build() == n && fanout.G_out[0] == expected);
    assert(single.build(false) == 1 && single.sz == vector<int>{n});
    assert(single.G_out.empty());
    assert(single.build() == 1 && single.G_out == vector<vector<int>>(1));
}

int main() {
    check_scc();
    int n = 300000;
    SCC chain(n);
    for (int v = 1; v < n; ++v) chain.add_edge(v - 1, v);
    int count = chain.build(false);
    assert(count == n && chain.G_out.empty());
    for (int v = 0; v < n; ++v) assert(chain[v] == v);
    chain.add_edge(n - 1, 0);
    count = chain.build();
    assert(count == 1 && chain.sz[0] == n && chain.G_out[0].empty());
}
