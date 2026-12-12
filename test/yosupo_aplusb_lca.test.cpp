#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/path/lca.cpp"
#include "../tree/path/lca.cpp"

void check_root(LCA& tree, int root) {
    vector<int> parent(tree.n, -1), depth(tree.n);
    queue<int> que;
    parent[root] = root;
    que.push(root);
    while (!que.empty()) {
        int v = que.front();
        que.pop();
        for (int u : tree.G[v]) {
            if (parent[u] != -1) continue;
            parent[u] = v;
            depth[u] = depth[v] + 1;
            que.push(u);
        }
    }

    tree.build(root);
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

void check_roots(LCA& tree) {
    for (int root = 0; root < tree.n; ++root) check_root(tree, root);
}

int main() {
    LCA empty(0);
    empty.eulertour();
    empty.build();
    const LCA empty_graph(vector<vector<int>>{});
    assert(empty.vs.empty() && empty_graph.depth.empty() && empty_graph.id.empty());
    LCA tree(5);
    tree.add_edge(3, 4);
    tree.add_edge(0, 1);
    tree.add_edge(0, 3);
    tree.add_edge(3, 2);
    tree.eulertour(3);
    assert((tree.vs == vector<int>{3, 4, 3, 0, 1, 0, 3, 2, 3}));
    assert((tree.depth == vector<int>{1, 2, 1, 0, 1}));
    assert((tree.id == vector<int>{3, 4, 7, 0, 1}));
    check_roots(tree);
    const LCA rooted(tree.G, 3);
    assert(rooted.lca(2, 4) == 3 && rooted.dist(1, 2) == 3);

    int n = 200000;
    LCA path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    path.build(n - 1);
    assert(path.lca(0, n / 2) == n / 2 && path.dist(0, n - 1) == n - 1);
    path.build(n / 2);
    assert(path.lca(0, n - 1) == n / 2 && path.depth[0] == n / 2);

    for (int size : {63, 64, 65, 66, 127, 128, 129, 130, 193, 194}) {
        for (int shape = 0; shape < 3; ++shape) {
            LCA boundary(size);
            for (int v = 1; v < size; ++v) {
                int parent = shape == 0 ? v - 1 : shape == 1 ? 0 : (v - 1) / 2;
                boundary.add_edge(parent, v);
            }
            for (int root : {0, size / 2, size - 1}) check_root(boundary, root);
        }
    }
    mt19937 rng(494);
    for (int n = 1; n <= 32; ++n) {
        for (int rep = 0; rep < 4; ++rep) {
            LCA random_tree(n);
            vector<pair<int, int>> edges;
            for (int v = 1; v < n; ++v) edges.emplace_back(rng() % v, v);
            shuffle(edges.begin(), edges.end(), rng);
            for (auto [u, v] : edges) random_tree.add_edge(u, v);
            check_roots(random_tree);
        }
    }
}
