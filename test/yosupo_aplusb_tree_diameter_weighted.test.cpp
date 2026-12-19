#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/structure/diameter_weighted.cpp"
#include "../tree/structure/diameter_from_edges.cpp"
#include "../tree/structure/diameter.cpp"

using Tree = vector<vector<pair<int, long long>>>;

void add_edge(Tree &g, int u, int v, long long w) {
    g[u].emplace_back(v, w);
    g[v].emplace_back(u, w);
}

void check_path(const Tree &g, long long length, const vector<int> &path) {
    int n = g.size();
    assert(!path.empty());
    vector<bool> seen(n);
    long long sum = 0;
    int prev = -1;
    for (int v : path) {
        assert(0 <= v && v < n && !seen[v]);
        seen[v] = true;
        if (prev != -1) {
            auto edge = find_if(g[v].begin(), g[v].end(), [&](auto e) { return e.first == prev; });
            assert(edge != g[v].end());
            sum += edge->second;
        }
        prev = v;
    }
    assert(sum == length);
}

void check(const Tree &g) {
    static mt19937 rng(812);
    int n = g.size();
    vector<tuple<int, int, long long>> edges;
    for (int v = 0; v < n; ++v) for (auto [u, w] : g[v]) {
        if (v < u) edges.emplace_back(v, u, w);
    }
    shuffle(edges.begin(), edges.end(), rng);
    for (auto &[a, b, w] : edges) if (rng() & 1) swap(a, b);
    auto [edge_length, edge_path] = tree_diameter_from_edges(n, edges);
    auto [length, path] = tree_diameter_path(g);
    auto [dist_length, ends] = tree_diameter(g);
    assert(diameter(g) == length && dist_length == length);
    assert(tree_diameter_weighted(g) == make_pair(length, ends));
    assert(tree_diameter_weighted_path(g) == make_pair(length, path));
    assert(edge_length == length);
    if (g.empty()) {
        assert(edge_path.empty());
        assert(length == 0 && path.empty());
        assert(ends == make_pair(-1, -1));
        return;
    }
    vector<vector<long long>> dist(n, vector<long long>(n));
    long long longest = 0;
    for (int s = 0; s < n; ++s) {
        auto dfs = [&](auto &&self, int v, int parent) -> void {
            for (auto [u, w] : g[v]) if (u != parent) {
                dist[s][u] = dist[s][v] + w;
                longest = max(longest, dist[s][u]);
                self(self, u, v);
            }
        };
        dfs(dfs, s, -1);
    }
    assert(length == longest);
    assert(0 <= ends.first && ends.first < n && 0 <= ends.second && ends.second < n);
    assert(dist[ends.first][ends.second] == longest);
    assert(!path.empty());
    assert(minmax(path.front(), path.back()) == minmax(ends.first, ends.second));
    check_path(g, length, path);
    check_path(g, edge_length, edge_path);
}

int main() {
    check({});
    check(Tree(1));
    Tree star(4);
    for (int v = 1; v < 4; ++v) add_edge(star, 0, v, 0);
    check(star);
    star[0][1].second = star[2][0].second = 5000000000LL;
    check(star);

    Tree heavy(6);
    for (int v = 1; v < 6; ++v) add_edge(heavy, 0, v, LLONG_MAX / 2);
    check(heavy);

    mt19937 rng(441);
    for (int trial = 0; trial < 1000; ++trial) {
        int n = 1 + rng() % 16;
        Tree g(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        for (int v = 1; v < n; ++v) add_edge(g, order[v], order[rng() % v], rng() % 5);
        check(g);
    }
}
