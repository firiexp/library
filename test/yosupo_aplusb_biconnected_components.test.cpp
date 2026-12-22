#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/connectivity/biconnected_components.cpp"

bool connected(unsigned mask, const vector<unsigned> &adj) {
    if (mask == 0) return true;
    unsigned reached = mask & -mask;
    unsigned previous;
    do {
        previous = reached;
        for (int v = 0; v < int(adj.size()); ++v)
            if (reached >> v & 1) reached |= adj[v] & mask;
    } while (reached != previous);
    return reached == mask;
}

vector<unsigned> reference_blocks(int n, const vector<pair<int, int>> &edges) {
    vector<unsigned> adj(n);
    for (auto [u, v] : edges) {
        adj[u] |= 1u << v;
        adj[v] |= 1u << u;
    }
    vector<unsigned> blocks;
    for (unsigned mask = (1u << n) - 1; mask > 0; --mask) {
        if (any_of(blocks.begin(), blocks.end(), [&](unsigned b) { return (mask & b) == mask; })) continue;
        if (!connected(mask, adj)) continue;
        bool block = true;
        for (int v = 0; v < n; ++v)
            if ((mask >> v & 1) && !connected(mask ^ (1u << v), adj)) block = false;
        if (block) blocks.push_back(mask);
    }
    sort(blocks.begin(), blocks.end());
    return blocks;
}

template<class T>
vector<vector<T>> snapshot(const graph_detail::BlockList<T> &groups) {
    vector<vector<T>> result;
    result.reserve(groups.size());
    for (size_t i = 0; i < groups.size(); ++i) {
        auto row = groups[i];
        result.emplace_back(row.begin(), row.end());
        assert(row.size() == result.back().size());
        assert(row.empty() == result.back().empty());
        for (size_t j = 0; j < row.size(); ++j) assert(row[j] == result.back()[j]);
    }
    return result;
}

void check(BiconnectedComponents &g, int n, const vector<pair<int, int>> &edges) {
    int count = g.build(false);
    auto vertices = snapshot(g.bcc_vertices);
    assert(g.bcc_edges.empty());
    auto ord = g.ord, low = g.low, par = g.par;
    int full_count = g.build();
    assert(full_count == count && int(g.bcc_edges.size()) == count);
    assert(snapshot(g.bcc_vertices) == vertices && g.ord == ord && g.low == low && g.par == par);
    vector<unsigned> masks;
    for (int i = 0; i < count; ++i) {
        unsigned mask = 0;
        for (int v : vertices[i]) {
            assert(0 <= v && v < n && !(mask >> v & 1));
            mask |= 1u << v;
        }
        masks.push_back(mask);
        vector<pair<int, int>> expected;
        for (auto [u, v] : edges)
            if (u != v && (mask >> u & 1) && (mask >> v & 1)) expected.push_back(minmax(u, v));
        auto row = g.bcc_edges[i];
        vector<pair<int, int>> actual(row.begin(), row.end());
        sort(actual.begin(), actual.end());
        sort(expected.begin(), expected.end());
        assert(actual == expected);
    }
    sort(masks.begin(), masks.end());
    assert(masks == reference_blocks(n, edges));
}

void check_large() {
    int n = 200000;
    BiconnectedComponents g(n);
    for (int i = 1; i < n; ++i) g.add_edge(i, i - 1);
    int count = g.build(false);
    assert(count == n - 1 && g.bcc_edges.empty());
    for (int i = 0; i < count; ++i) {
        auto row = g.component_vertices(i);
        assert(row.size() == 2 && row[0] == n - 2 - i && row[1] == n - 1 - i);
    }
    g.add_edge(0, n - 1);
    for (int i = 0; i < n; ++i) g.add_edge(n - 1, 0);
    count = g.build();
    assert(count == 1 && g.bcc_vertices[0].size() == size_t(n));
    assert(g.bcc_edges[0].size() == size_t(2 * n));
    count = g.build(false);
    assert(count == 1 && g.bcc_edges.empty() && g.component_vertices(0).size() == size_t(n));
}

int main() {
    check_large();
    BiconnectedComponents fixed(8);
    vector<pair<int, int>> edges{{3, 1}, {1, 4}, {4, 3}, {1, 0}, {0, 1}, {5, 6}, {7, 7}};
    for (auto [u, v] : edges) fixed.add_edge(u, v);
    fixed.build();
    vector<vector<pair<int, int>>> expected_edges{{{1, 4}, {3, 4}, {1, 3}}, {{0, 1}, {0, 1}}, {{5, 6}}, {}, {}};
    vector<vector<int>> expected_vertices{{1, 4, 3}, {0, 1}, {5, 6}, {2}, {7}};
    assert(snapshot(fixed.bcc_edges) == expected_edges && snapshot(fixed.bcc_vertices) == expected_vertices);
    check(fixed, 8, edges);
    assert(snapshot(fixed.bcc_edges) == expected_edges && snapshot(fixed.bcc_vertices) == expected_vertices);

    mt19937 rng(506);
    for (int n = 0; n <= 7; ++n) for (int tc = 0; tc < 100; ++tc) {
        BiconnectedComponents g(n);
        vector<pair<int, int>> input;
        check(g, n, input);
        for (int phase = 0; n > 0 && phase < 3; ++phase) {
            for (int m = rng() % 9; m > 0; --m) {
                int u = rng() % n, v = rng() % n;
                g.add_edge(u, v);
                input.emplace_back(u, v);
            }
            check(g, n, input);
        }
    }
}
