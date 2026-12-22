#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/unionfind/unionfind.cpp"
#include "../graph/basic/cycle_detection_undirected.cpp"

void check(int n, const vector<pair<int, int>> &edges) {
    UnionFind components(n);
    bool has_cycle = false;
    for (auto [u, v] : edges) {
        if (!components.unite(u, v)) {
            has_cycle = true;
            break;
        }
    }

    auto [vertices, edge_ids] = cycle_detection_undirected(edges, n);
    assert(!vertices.empty() == has_cycle);
    assert(vertices.size() == edge_ids.size());
    vector<bool> used_vertex(n), used_edge(edges.size());
    for (int i = 0, length = vertices.size(); i < length; ++i) {
        int v = vertices[i], next = vertices[(i + 1) % length], id = edge_ids[i];
        assert(0 <= v && v < n && !used_vertex[v]);
        assert(0 <= id && id < n && size_t(id) < edges.size() && !used_edge[id]);
        used_vertex[v] = used_edge[id] = true;
        auto [a, b] = edges[id];
        assert((v == a && next == b) || (v == b && next == a));
    }
}

int main() {
    check(0, {});
    check(1, {});
    check(1, {{0, 0}});
    check(2, {{0, 1}});
    check(2, vector<pair<int, int>>(200000, {1, 0}));
    check(4, {{0, 1}, {2, 3}, {1, 2}, {3, 0}, {1, 1}});
    check(7, {{0, 1}, {2, 3}, {2, 4}, {5, 6}, {2, 5}, {4, 6}, {0, 1}, {0, 0}});
    check(8, {});
    check(6, {{0, 1}, {2, 3}, {2, 4}});
    check(6, {{0, 1}, {4, 4}});
    check(5, {{3, 2}, {2, 3}});
    check(6, {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 2}});

    mt19937 rng(507);
    for (unsigned mask = 0; mask < (1u << 10); ++mask) {
        vector<pair<int, int>> edges;
        int bit = 0;
        for (int u = 0; u < 4; ++u) {
            for (int v = u; v < 4; ++v, ++bit) {
                if (mask >> bit & 1u) edges.emplace_back(u, v);
            }
        }
        shuffle(edges.begin(), edges.end(), rng);
        check(4, edges);
    }
    for (int n = 2; n <= 80; ++n) {
        vector<pair<int, int>> tree;
        tree.reserve(n);
        for (int v = 1; v < n; ++v) tree.emplace_back(v, rng() % v);
        shuffle(tree.begin(), tree.end(), rng);
        check(n, tree);
        tree.emplace_back(n - 1, rng() % (n - 1));
        check(n, tree);
        shuffle(tree.begin(), tree.end(), rng);
        check(n, tree);
    }
    for (int tc = 0; tc < 2000; ++tc) {
        int n = 1 + rng() % 20, m = rng() % (2 * n);
        vector<pair<int, int>> edges;
        edges.reserve(m);
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % n, rng() % n);
        check(n, edges);
    }

    int n = 300000;
    vector<pair<int, int>> path;
    path.reserve(n);
    for (int i = 1; i < n; ++i) path.emplace_back(i - 1, i);
    check(n, path);
    path.emplace_back(n - 1, n / 2);
    check(n, path);
    path.back() = {n - 1, 0};
    check(n, path);
    shuffle(path.begin(), path.end(), rng);
    check(n, path);
}
