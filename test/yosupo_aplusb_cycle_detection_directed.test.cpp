#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/directed/cycle_detection_directed.cpp"

void check(int n, const vector<pair<int, int>> &edges, bool has_cycle) {
    vector<vector<int>> g(n);
    vector<vector<pair<int, int>>> labelled(n);
    int id = 7;
    for (auto [u, v] : edges) {
        g[u].push_back(v);
        labelled[u].push_back({v, id});
        id -= 3;
    }

    auto check_vertices = [&](const vector<int> &vertices) {
        assert(!vertices.empty() == has_cycle);
        vector<bool> used(n);
        for (int i = 0, k = vertices.size(); i < k; ++i) {
            int v = vertices[i], to = vertices[(i + 1) % k];
            assert(0 <= v && v < n && !used[v]);
            used[v] = true;
            assert(find(g[v].begin(), g[v].end(), to) != g[v].end());
        }
    };
    check_vertices(cycle_detection_directed_vertices(g));
    auto ids = cycle_detection_directed(edges, n);
    vector<int> from;
    for (int e : ids) {
        assert(0 <= e && size_t(e) < edges.size());
        from.push_back(edges[e].first);
    }
    check_vertices(from);
    for (int i = 0, k = ids.size(); i < k; ++i) assert(edges[ids[i]].second == from[(i + 1) % k]);
    auto [vertices, edge_ids] = cycle_detection_directed_with_edges(labelled);
    assert(edge_ids == cycle_detection_directed(labelled));
    check_vertices(vertices);
    assert(vertices.size() == edge_ids.size());
    for (int i = 0, k = vertices.size(); i < k; ++i) {
        const auto &out = labelled[vertices[i]];
        auto edge = make_pair(vertices[(i + 1) % k], edge_ids[i]);
        assert(find(out.begin(), out.end(), edge) != out.end());
    }
}

int main() {
    check(0, {}, false);
    check(1, {}, false);
    check(1, {{0, 0}}, true);
    check(2, vector<pair<int, int>>(10000, {0, 1}), false);
    check(5, {{0, 1}, {0, 2}, {2, 1}, {2, 1}}, false);
    check(4, {{0, 1}, {3, 3}}, true);
    check(3, {{0, 1}, {0, 1}, {1, 0}}, true);
    check(8, {{0, 1}, {2, 3}, {3, 4}, {3, 5}, {5, 6}, {6, 4}, {6, 3}}, true);
    assert(cycle_detection_directed({{{0, -19}}}) == vector<int>{-19});

    auto extreme = cycle_detection_directed({{{1, INT_MIN}}, {{0, INT_MAX}}});
    assert(extreme == vector<int>({INT_MIN, INT_MAX}));

    vector<pair<int, int>> input{{1, 0}, {2, 1}, {1, 0}, {1, 1}, {0, 2}};
    using DirectedEdges = graph_detail::CSR<graph_detail::CSRKind::directed_edge_ids>;
    DirectedEdges forward(4, input), reverse(4, input, true);
    assert(forward.start == vector<int>({0, 1, 4, 5, 5}));
    assert(forward.elist == vector<int>({4, 0, 2, 3, 1}));
    assert(reverse.start == vector<int>({0, 2, 4, 5, 5}));
    assert(reverse.elist == vector<int>({0, 2, 1, 3, 4}));

    mt19937 rng(110);
    for (int t = 0; t < 2000; ++t) {
        int n = 1 + rng() % 12;
        int m = rng() % (n * 3);
        vector<pair<int, int>> input;
        input.reserve(m);
        vector<vector<int>> reachable(n, vector<int>(n));
        for (int j = 0; j < m; ++j) {
            int u = rng() % n, v = rng() % n;
            if (t % 3 == 0) {
                if (u == v) continue;
                if (u > v) swap(u, v);
            }
            input.emplace_back(u, v);
            reachable[u][v] = 1;
        }
        for (int k = 0; k < n; ++k)
            for (int u = 0; u < n; ++u)
                if (reachable[u][k])
                    for (int v = 0; v < n; ++v) reachable[u][v] |= reachable[k][v];
        bool cycle = false;
        for (int i = 0; i < n; ++i) cycle |= reachable[i][i];
        check(n, input, cycle);
    }
    int n = 300000;
    vector<pair<int, int>> edges;
    edges.reserve(n);
    for (int v = 1; v < n; ++v) edges.emplace_back(v - 1, v);
    check(n, edges, false);
    edges.emplace_back(n - 1, n / 2);
    check(n, edges, true);
    edges.back() = {n - 1, 0};
    check(n, edges, true);
}
