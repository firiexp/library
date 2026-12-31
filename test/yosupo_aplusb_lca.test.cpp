#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/path/lca.cpp"
#include "../tree/path/lca.cpp"

inline void check_root(LCA& tree, const vector<vector<int>>& graph, int root) {
    vector<int> parent(tree.n, -1), depth(tree.n);
    queue<int> que;
    parent[root] = root;
    que.push(root);
    while (!que.empty()) {
        int v = que.front();
        que.pop();
        for (int u : graph[v]) {
            if (parent[u] != -1) continue;
            parent[u] = v;
            depth[u] = depth[v] + 1;
            que.push(u);
        }
    }

    vector<int> tour;
    auto dfs = [&](auto&& self, int v) -> void {
        tour.push_back(v);
        for (int u : graph[v]) if (parent[u] == v) {
            self(self, u);
            tour.push_back(v);
        }
    };
    dfs(dfs, root);
    tree.eulertour(root);
    assert(tree.vs == tour && tree.depth == depth);
    tree.build(root);
    assert(tree.vs == tour);
    const LCA& index = tree;
    assert(index.depth == depth);
    assert((int)index.vs.size() == 2 * tree.n - 1);
    for (int u = 0; u < tree.n; ++u) {
        assert(index.id[u] == find(index.vs.begin(), index.vs.end(), u) - index.vs.begin());
        for (int v = 0; v < tree.n; ++v) {
            int a = u, b = v;
            while (depth[a] > depth[b]) a = parent[a];
            while (depth[b] > depth[a]) b = parent[b];
            while (a != b) {
                a = parent[a];
                b = parent[b];
            }
            assert(index.lca(u, v) == a);
            assert(index.dist(u, v) == depth[u] + depth[v] - 2 * depth[a]);
        }
    }
}

inline void add_edge(LCA& tree, vector<vector<int>>& graph, int u, int v) {
    tree.add_edge(u, v);
    graph[u].push_back(v);
    graph[v].push_back(u);
}

int main() {
    LCA empty(0);
    empty.eulertour();
    empty.build();
    const LCA empty_graph(vector<vector<int>>{});
    assert(empty.vs.empty() && empty_graph.depth.empty() && empty_graph.id.empty());
    LCA tree(5);
    vector<vector<int>> graph(5);
    add_edge(tree, graph, 3, 4);
    add_edge(tree, graph, 0, 1);
    add_edge(tree, graph, 0, 3);
    add_edge(tree, graph, 3, 2);
    tree.eulertour(3);
    assert((tree.vs == vector<int>{3, 4, 3, 0, 1, 0, 3, 2, 3}));
    assert((tree.depth == vector<int>{1, 2, 1, 0, 1}));
    assert((tree.id == vector<int>{3, 4, 7, 0, 1}));
    const LCA rooted(graph, 3);
    assert(rooted.vs == tree.vs && rooted.id == tree.id);
    for (int root = 0; root < tree.n; ++root) check_root(tree, graph, root);
    assert(rooted.lca(2, 4) == 3 && rooted.dist(1, 2) == 3);

    LCA copy = rooted;
    copy.eulertour(1);
    check_root(copy, graph, 1);
    assert(rooted.lca(1, 4) == 3 && copy.lca(1, 4) == 1);

    int n = 200000;
    LCA path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    path.build(n - 1);
    assert(path.lca(0, n / 2) == n / 2 && path.dist(0, n - 1) == n - 1);
    path.build(n / 2);
    assert(path.lca(0, n - 1) == n / 2 && path.depth[0] == n / 2);

    LCA star(n);
    for (int i = n - 1; i > 0; --i) star.add_edge(0, i);
    star.build();
    for (int i = 1; i < n; ++i) {
        assert(star.id[i] == (n - 1 - i) * 2 + 1);
        assert(star.vs[star.id[i]] == i && star.vs[star.id[i] + 1] == 0);
    }
    star.eulertour(n - 2);
    assert(star.vs.back() == n - 2 && star.depth[n - 1] == 2);
    star.build(n - 3);
    assert(star.lca(n - 2, n - 3) == n - 3 && star.lca(1, 2) == 0);

    for (int size : {8, 9, 10, 19, 20, 63, 64, 65, 66, 127, 128, 129, 130, 193, 194, 256, 257, 258}) {
        for (int shape = 0; shape < 3; ++shape) {
            LCA boundary(size);
            vector<vector<int>> g(size);
            for (int v = 1; v < size; ++v) {
                int parent = shape == 0 ? v - 1 : shape == 1 ? 0 : (v - 1) / 2;
                add_edge(boundary, g, parent, v);
            }
            for (int root : {0, size / 2, size - 1}) check_root(boundary, g, root);
        }
    }
    mt19937 rng(494);
    for (int n = 1; n <= 32; ++n) {
        for (int rep = 0; rep < 4; ++rep) {
            LCA random_tree(n);
            vector<pair<int, int>> edges;
            for (int v = 1; v < n; ++v) edges.emplace_back(rng() % v, v);
            shuffle(edges.begin(), edges.end(), rng);
            vector<vector<int>> g(n);
            for (auto [u, v] : edges) add_edge(random_tree, g, u, v);
            for (int root = 0; root < n; ++root) {
                check_root(random_tree, g, root);
                LCA from_graph(g, root);
                assert(random_tree.vs == from_graph.vs);
            }
        }
    }
}
