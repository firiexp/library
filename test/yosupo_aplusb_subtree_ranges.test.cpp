#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/subtree/subtree_ranges.cpp"

void check(const vector<int>& parent) {
    int n = parent.size();
    vector<vector<int>> children(n);
    for (int v = 1; v < n; ++v) children[parent[v]].push_back(v);
    vector<pair<int, int>> expected(n);
    int pos = 0;
    auto dfs = [&](auto&& self, int v) -> void {
        expected[v].first = pos++;
        for (int u : children[v]) self(self, u);
        expected[v].second = pos;
    };
    if (n) dfs(dfs, 0);
    assert(subtree_ranges(parent) == expected);
}

void check_edges(const vector<int>& parent, mt19937& rng) {
    int n = parent.size();
    vector<int> label(n);
    iota(label.begin(), label.end(), 0);
    shuffle(label.begin(), label.end(), rng);
    vector<pair<int, int>> edges;
    for (int v = 1; v < n; ++v) {
        int a = label[v], b = label[parent[v]];
        if (rng() & 1) swap(a, b);
        edges.emplace_back(a, b);
    }
    shuffle(edges.begin(), edges.end(), rng);
    auto ranges = subtree_ranges(n, edges, label[0]);
    vector<bool> seen(n);
    for (int v = 0; v < n; ++v) {
        auto [l, r] = ranges[label[v]];
        assert(0 <= l && l < r && r <= n && !seen[l]);
        seen[l] = true;
        vector<bool> ancestor(n);
        for (int u = v; u != -1; u = parent[u]) ancestor[u] = true;
        for (int u = 0; u < n; ++u) {
            auto [a, b] = ranges[label[u]];
            assert((a <= l && l < b) == ancestor[u]);
        }
    }
}

int main() {
    mt19937 rng(20261219);
    assert(subtree_ranges(1, {}) == vector(1, make_pair(0, 1)));
    auto example = subtree_ranges(5, {{1, 3}, {4, 2}, {0, 3}, {3, 4}}, 4);
    assert(example[3] == make_pair(2, 5));
    assert(example[1].first == 3 && example[0].first == 4);
    check({});
    vector<int> parent = {-1};
    auto enumerate = [&](auto&& self) -> void {
        check(parent);
        check_edges(parent, rng);
        int n = parent.size();
        if (n == 9) return;
        for (int p = 0; p < n; ++p) {
            parent.push_back(p);
            self(self);
            parent.pop_back();
        }
    };
    enumerate(enumerate);

    for (int tc = 0; tc < 1000; ++tc) {
        int n = rng() % 500 + 1;
        parent.assign(n, -1);
        for (int v = 1; v < n; ++v) parent[v] = rng() % v;
        check(parent);
        check_edges(parent, rng);
    }
    int n = 500000;
    parent.resize(n);
    iota(parent.begin(), parent.end(), -1);
    vector<pair<int, int>> edges;
    for (int v = 1; v < n; ++v) edges.emplace_back(v - 1, v);
    shuffle(edges.begin(), edges.end(), rng);
    auto reversed = subtree_ranges(n, edges, n - 1);
    for (int v = 0; v < n; ++v) assert(reversed[v] == make_pair(n - 1 - v, n));
    for (auto& [u, v] : edges) u = 0;
    auto leaves = subtree_ranges(n, edges);
    assert(leaves[0] == make_pair(0, n));
    for (int i = 1; i < n; ++i) assert(leaves[edges[i - 1].second] == make_pair(i, i + 1));
    auto line = subtree_ranges(parent);
    for (int v = 0; v < n; ++v) assert(line[v] == make_pair(v, n));
    fill(parent.begin() + 1, parent.end(), 0);
    auto star = subtree_ranges(parent);
    assert(star[0] == make_pair(0, n));
    for (int v = 1; v < n; ++v) assert(star[v] == make_pair(v, v + 1));
}
