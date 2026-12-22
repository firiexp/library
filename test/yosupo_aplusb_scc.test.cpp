#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/directed/scc.cpp"

vector<vector<int>> unpack(const graph_detail::BlockList<int> &rows) {
    vector<vector<int>> result(rows.size());
    for (size_t i = 0; i < rows.size(); ++i) {
        auto row = rows[i];
        result[i].assign(row.begin(), row.end());
        assert(row.size() == result[i].size());
        assert(row.empty() == result[i].empty());
        for (size_t j = 0; j < row.size(); ++j) assert(row[j] == result[i][j]);
    }
    return result;
}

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
    assert(g.sz == sizes);
    for (int size : sizes) assert(size > 0);
    vector<set<int>> dag(k);
    for (auto [u, v] : edges) {
        if (g[u] == g[v]) continue;
        assert(g[u] < g[v]);
        dag[g[u]].insert(g[v]);
    }
    auto output = unpack(g.G_out);
    for (int c = 0; c < k; ++c)
        assert(output[c] == vector<int>(dag[c].begin(), dag[c].end()));
    auto cmp = g.cmp;
    auto out = g.G_out;
    for (bool build_dag : {false, false, true, true, false}) {
        int count = g.build(build_dag);
        assert(count == k);
        assert(g.cmp == cmp && g.sz == sizes);
        assert(unpack(as_const(g).groups()) == expected_groups);
        assert(unpack(out) == output);
        if (build_dag) assert(unpack(g.G_out) == output);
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
    int count = fanout.build();
    assert(count == n);
    vector<int> expected(n - 1);
    iota(expected.begin(), expected.end(), 1);
    auto equals = [&](const auto &g) {
        auto row = g.G_out[0];
        return equal(row.begin(), row.end(), expected.begin(), expected.end());
    };
    assert(fanout[0] == 0 && equals(fanout));
    for (int c = 1; c < n; ++c) assert(fanout.G_out[c].empty());
    count = single.build();
    assert(count == 1 && single.sz == vector<int>{n});
    assert(single.G_out.size() == 1 && single.G_out[0].empty());
    auto cmp = fanout.cmp, sizes = fanout.sz;
    count = fanout.build(false);
    assert(count == n);
    assert(fanout.cmp == cmp && fanout.sz == sizes && fanout.G_out.empty());
    count = fanout.build();
    assert(count == n && equals(fanout));
    count = single.build(false);
    assert(count == 1 && single.sz == vector<int>{n});
    assert(single.G_out.empty());
    count = single.build();
    assert(count == 1 && single.G_out.size() == 1 && single.G_out[0].empty());
}

int main() {
    check_scc();
    int n = 300000;
    SCC chain(n);
    for (int v = 1; v < n; ++v) chain.add_edge(v - 1, v);
    int count = chain.build(false);
    assert(count == n && chain.G_out.empty());
    for (int v = 0; v < n; ++v) assert(chain[v] == v);
    auto groups = chain.groups();
    count = chain.build();
    assert(count == n && chain.G_out.size() == size_t(n));
    for (int v = 0; v + 1 < n; ++v) {
        auto successors = chain.G_out[v];
        assert(successors.size() == 1 && successors[0] == v + 1);
    }
    assert(chain.G_out[n - 1].empty());
    chain.add_edge(n - 1, 0);
    count = chain.build();
    assert(count == 1 && chain.sz[0] == n && chain.G_out[0].empty());
    auto cycle = chain.groups();
    assert(groups.size() == size_t(n) && cycle.size() == 1);
    for (int v = 0; v < n; ++v) {
        assert(groups[v].size() == 1 && groups[v][0] == v);
        assert(cycle[0][v] == v);
    }
}
