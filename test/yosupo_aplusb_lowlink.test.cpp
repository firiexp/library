#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/connectivity/lowlink.cpp"
#include "../graph/connectivity/lowlink.cpp"
#include "../graph/connectivity/bridge_tree.cpp"
#include "../graph/connectivity/edge_failure_connectivity.cpp"
#include "../graph/connectivity/block_cut_tree.cpp"
#include "../graph/connectivity/vertex_failure_connectivity.cpp"

inline void check_adjacency(const vector<vector<int>> &adj) {
    LowLink g(adj);
    TwoEdgeConnectedComponents tecc(adj);
    BridgeTree bt(adj);
    BiconnectedComponents bcc(adj);
    BlockCutTree bct(adj);
    EdgeFailureConnectivity ef(adj);
    VertexFailureConnectivity vf(adj);
    assert(tecc.id == bt.id);
    assert(tecc.out.data == bt.nodes.data && tecc.out.ends == bt.nodes.ends);
    assert(bcc.bcc_vertices.size() == size_t(bct.block_count));
    auto ids = bcc.component_ids();
    assert(ids == bct.component_ids());
    int e = 0;
    for (int u = 0; u < int(adj.size()); ++u) {
        int c = tecc.component_id(u);
        assert(c == bt.component_id(u));
        auto a = tecc.component_vertices(c), b = bt.component_vertices(c);
        assert(equal(a.begin(), a.end(), b.begin(), b.end()));
        assert(!ids[u].empty());
        assert(g.is_cut_vertex(u) == (ids[u].size() > 1));
        assert(g.is_cut_vertex(u) == bct.is_cut_vertex(u));
        assert(g.is_cut_vertex(u) == vf.is_cut_vertex(u));
        if (ids[u].size() == 1) assert(bct.id[u] == ids[u][0]);
        else assert(bct.rev[bct.id[u]] == u);
        for (int i : ids[u]) {
            auto vs = bcc.component_vertices(i), members = bct.component_vertices(i);
            assert(equal(vs.begin(), vs.end(), members.begin(), members.end()));
            assert(find(vs.begin(), vs.end(), u) != vs.end());
        }
        int loops = 0;
        for (int v : adj[u]) {
            if (v < u || (v == u && ++loops % 2 == 0)) continue;
            assert(tecc.edges[e] == make_pair(u, v));
            bool bridge = g.is_bridge(u, v);
            assert(bridge == tecc.is_bridge_edge(e));
            assert(bridge == bt.is_bridge(u, v));
            assert(bridge == bcc.is_bridge(u, v));
            assert(bridge == ef.is_bridge(u, v));
            assert(bridge != ef.connected_without_edge(u, v, e));
            ++e;
        }
    }
    assert(e == int(tecc.edges.size()));
}

inline int components(int n, const vector<pair<int, int>> &edges, int vertex, int edge) {
    vector<vector<int>> g(n);
    for (int i = 0; i < (int)edges.size(); ++i) {
        auto [u, v] = edges[i];
        if (i == edge || u == vertex || v == vertex) continue;
        g[u].push_back(v);
        g[v].push_back(u);
    }
    vector<bool> seen(n);
    int count = 0;
    for (int v = 0; v < n; ++v) {
        if (v == vertex || seen[v]) continue;
        ++count;
        vector<int> q{v};
        seen[v] = true;
        for (int p = 0; p < (int)q.size(); ++p) {
            for (int u : g[q[p]]) {
                if (seen[u]) continue;
                seen[u] = true;
                q.push_back(u);
            }
        }
    }
    return count;
}

inline void check(int n, const vector<pair<int, int>> &edges) {
    vector<vector<int>> adj(n);
    for (auto [u, v] : edges) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
    check_adjacency(adj);
    LowLink g(n);
    TwoEdgeConnectedComponents tecc(n);
    BridgeTree tree(n);
    for (int i = 0; i < (int)edges.size(); ++i) {
        auto [u, v] = edges[i];
        g.add_edge(u, v);
        int id = tecc.add_edge(u, v);
        assert(id == i);
        tree.add_edge(u, v);
    }
    auto input = g.edges;
    int base = components(n, edges, -1, -1);
    vector<pair<int, int>> bridges;
    for (int i = 0; i < (int)edges.size(); ++i) {
        auto [u, v] = edges[i];
        if (components(n, edges, -1, i) > base) bridges.emplace_back(min(u, v), max(u, v));
    }
    sort(bridges.begin(), bridges.end());
    vector<int> group(n);
    iota(group.begin(), group.end(), 0);
    auto is_bridge = [&](int u, int v) {
        return binary_search(bridges.begin(), bridges.end(), make_pair(min(u, v), max(u, v)));
    };
    for (auto [u, v] : edges) {
        if (is_bridge(u, v)) continue;
        int from = group[u], to = group[v];
        replace(group.begin(), group.end(), from, to);
    }
    vector<int> articulation;
    for (int v = 0; v < n; ++v)
        if (components(n, edges, v, -1) > base) articulation.push_back(v);
    g.build();
    auto ord = g.ord, low = g.low, par = g.par;
    for (int repeat = 0; repeat < 2; ++repeat) {
        assert(g.edges == input && g.bridge == bridges && g.articulation == articulation);
        assert(g.ord == ord && g.low == low && g.par == par);
        for (int v = 0; v < n; ++v)
            assert(bool(g.cut[v]) == binary_search(articulation.begin(), articulation.end(), v));
        int k = tecc.build();
        int tree_size = tree.build();
        assert(k == base + (int)bridges.size() && tree_size == k);
        assert(tecc.ord == ord && tecc.low == low && tecc.par == par);
        for (int v = 0; v < n; ++v) {
            int subtree = 0;
            for (int u = 0; u < n; ++u) {
                int w = u;
                while (w != -1 && w != v) w = par[w];
                subtree += w == v;
            }
            assert(tecc.size[v] == subtree);
        }
        auto check_groups = [&](const vector<int> &id, const auto &nodes) {
            assert(int(nodes.size()) == k && int(nodes.data.size()) == n);
            vector<int> seen(n);
            int first = -1;
            for (int c = 0; c < k; ++c) {
                auto row = nodes[c];
                assert(!row.empty() && row[0] > first && is_sorted(row.begin(), row.end()));
                first = row[0];
                for (int v : row) {
                    assert(id[v] == c);
                    ++seen[v];
                }
            }
            for (int u = 0; u < n; ++u) {
                assert(seen[u] == 1);
                for (int v = 0; v < n; ++v)
                    assert((group[u] == group[v]) == (id[u] == id[v]));
            }
        };
        check_groups(tecc.id, tecc.out);
        check_groups(tree.id, tree.nodes);
        vector<vector<int>> adjacent(k);
        for (auto [u, v] : bridges) {
            adjacent[tree.id[u]].push_back(tree.id[v]);
            adjacent[tree.id[v]].push_back(tree.id[u]);
        }
        assert(int(tree.edges.size()) == k - base && int(tree.tree.size()) == k);
        vector<pair<int, int>> contracted, expected_edges;
        for (auto [u, v] : tree.edges) contracted.emplace_back(min(u, v), max(u, v));
        for (auto [u, v] : bridges) expected_edges.push_back(minmax(tree.id[u], tree.id[v]));
        sort(contracted.begin(), contracted.end());
        sort(expected_edges.begin(), expected_edges.end());
        assert(contracted == expected_edges);
        for (int c = 0; c < k; ++c) {
            auto row = tree.tree[c];
            vector<int> actual(row.begin(), row.end());
            sort(actual.begin(), actual.end());
            sort(adjacent[c].begin(), adjacent[c].end());
            assert(actual == adjacent[c]);
        }
        for (int i = 0; i < (int)edges.size(); ++i) {
            auto [u, v] = edges[i];
            bool expected = is_bridge(u, v);
            assert(as_const(g).is_bridge(u, v) == expected);
            assert(as_const(tecc).is_bridge(u, v) == expected);
            assert(tecc.is_bridge_edge(i) == expected);
        }
        g.build();
    }
}

inline void check_rebuild() {
    int n = 200000;
    TwoEdgeConnectedComponents g(n);
    int count = g.build();
    assert(count == n && g.out[n - 1][0] == n - 1);
    g.add_edge(0, n - 2);
    for (int i = n - 2; i > 1; --i) g.add_edge(i, i - 1);
    int e = g.add_edge(n - 1, 0);
    count = g.build();
    assert(count == n && g.is_bridge_edge(e) && g.component_id(1) == 1);
    g.add_edge(1, 0);
    count = g.build();
    assert(count == 2 && g.is_bridge_edge(e));
    auto row = g.component_vertices(0);
    assert(int(row.size()) == n - 1 && row[n - 2] == n - 2);
    g.add_edge(1, n - 1);
    count = g.build();
    assert(count == 1 && !g.is_bridge_edge(e) && g.out.size() == 1);
    assert(int(g.out[0].size()) == n && g.component_id(n - 1) == 0);
}

inline void check_bridge_tree_rebuild() {
    int n = 100000;
    BridgeTree tree(n);
    int k = tree.build();
    assert(k == n && tree.tree[0].empty() && tree.edges.empty());
    for (int i = 1; i < n - 1; ++i) tree.add_edge(i, 0);
    k = tree.build();
    assert(k == n && int(tree.tree[0].size()) == n - 2 && tree.tree[n - 1].empty());
    for (int i = 1; i < n - 1; ++i) {
        assert(tree.tree[i].size() == 1 && tree.tree[i][0] == 0);
        tree.add_edge(i, 0);
    }
    k = tree.build();
    assert(k == 2 && tree.edges.empty() && tree.tree[0].empty() && tree.tree[1].empty());
    tree.add_edge(0, n - 1);
    k = tree.build();
    assert(k == 2 && tree.edges.size() == 1 && tree.tree[0][0] == 1 && tree.tree[1][0] == 0);
    tree.add_edge(n - 1, 1);
    k = tree.build();
    assert(k == 1 && tree.edges.empty() && tree.tree[0].empty());
    assert(int(tree.component_vertices(0).size()) == n && !tree.is_bridge(0, n - 1));
}

inline void self_check() {
    check_bridge_tree_rebuild();
    check_rebuild();
    check_adjacency({{1, 0, 1, 0}, {0, 0, 2}, {1}, {}});
    const int path_size = 200000;
    LowLink path(path_size);
    for (int v = 1; v < path_size; ++v) path.add_edge(v - 1, v);
    path.build();
    assert((int)path.articulation.size() == path_size - 2);
    assert((int)path.bridge.size() == path_size - 1);
    path.add_edge(0, path_size - 1);
    path.build();
    assert(path.articulation.empty() && path.bridge.empty());
    path.edges.clear();
    path.add_edge(1, 1);
    path.build();
    assert(path.articulation.empty() && path.bridge.empty());
    for (int i = 0; i < path_size; ++i) {
        assert(path.par[i] == -1 && path.ord[i] == i && path.low[i] == i);
        assert(!path.is_cut_vertex(i));
    }
    for (int pivot : {2, 12345, path_size - 1}) {
        LowLink tree(path_size);
        tree.add_edge(0, pivot);
        tree.add_edge(pivot, 1);
        for (int i = path_size - 1; i >= 2; --i) if (i != pivot) tree.add_edge(1, i);
        tree.build();
        assert(tree.articulation == vector<int>({1, pivot}));
        assert(int(tree.bridge.size()) == path_size - 1);
        assert(tree.bridge[0] == make_pair(0, pivot));
        for (int i = 2; i < path_size; ++i) assert(tree.bridge[i - 1] == make_pair(1, i));
    }
    for (int n = 0; n <= 5; ++n) {
        vector<pair<int, int>> all;
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v) all.emplace_back(u, v);
        for (unsigned mask = 0; mask < (1u << all.size()); ++mask) {
            vector<pair<int, int>> edges;
            for (int i = 0; i < (int)all.size(); ++i)
                if (mask >> i & 1) edges.push_back(all[i]);
            check(n, edges);
        }
    }
    mt19937 rng(143);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = 1 + rng() % 15, m = rng() % 35;
        vector<pair<int, int>> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % n, rng() % n);
        check(n, edges);
    }
    for (int n : {2, 31, 32, 33, 1000, 65536}) {
        for (int b : {0, 1, n / 8, n / 2, n - 1}) {
            vector<pair<int, int>> edges;
            for (int v = 1; v <= b; ++v) edges.emplace_back(0, v);
            auto expected = edges;
            for (int order = 0; order < 3; ++order) {
                if (order == 1) reverse(edges.begin(), edges.end());
                if (order == 2) shuffle(edges.begin(), edges.end(), rng);
                LowLink g(n);
                for (auto [u, v] : edges) g.add_edge(v, u);
                g.build();
                assert(g.bridge == expected);
                g.build();
                assert(g.bridge == expected);
            }
        }
    }
}

int main() {
    self_check();
}
