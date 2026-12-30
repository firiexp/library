#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/path/jump_on_tree.cpp"

inline void check(JumpOnTree &jt, const vector<vector<int>> &g, int root) {
    jt.build(root);
    int n = jt.n;
    vector<int> parent(n, -1), depth(n), order{root};
    for (int i = 0; i < n; ++i) {
        int v = order[i];
        for (int u : g[v]) {
            if (u == parent[v]) continue;
            parent[u] = v;
            depth[u] = depth[v] + 1;
            order.push_back(u);
        }
    }
    assert(jt.depth == depth);
    for (int v = 0; v < n; ++v) {
        assert(jt.ancestor(v, -1) == -1);
        int u = v;
        for (int k = 0; k <= depth[v]; ++k) {
            assert(jt.ancestor(v, k) == u);
            u = parent[u];
        }
        assert(jt.ancestor(v, depth[v] + 1) == -1);
        assert(jt.ancestor(v, INT_MAX) == -1);
    }
    for (int s = 0; s < n; ++s) {
        for (int t = 0; t < n; ++t) {
            int u = s, v = t;
            vector<int> left, right;
            while (u != v) {
                if (depth[u] >= depth[v]) {
                    left.push_back(u);
                    u = parent[u];
                } else {
                    right.push_back(v);
                    v = parent[v];
                }
            }
            assert(jt.lca(s, t) == u);
            left.push_back(u);
            left.insert(left.end(), right.rbegin(), right.rend());
            assert(jt.dist(s, t) == int(left.size()) - 1);
            assert(jt.jump(s, t, -1) == -1);
            for (int k = 0; k < int(left.size()); ++k) assert(jt.jump(s, t, k) == left[k]);
            assert(jt.jump(s, t, left.size()) == -1);
            assert(jt.jump(s, t, INT_MAX) == -1);
        }
    }
}

inline void check_tree(int n, const vector<pair<int, int>> &edges, const vector<int> &roots) {
    JumpOnTree jt(n);
    vector<vector<int>> g(n);
    for (auto [u, v] : edges) {
        jt.add_edge(u, v);
        g[u].push_back(v);
        g[v].push_back(u);
    }
    for (int root : roots) check(jt, g, root);
}

inline void self_check() {
    JumpOnTree empty(0);
    empty.build();
    assert(empty.depth.empty());

    for (int n : {1, 2, 3, 4, 7, 8, 9, 16, 17, 32, 33}) {
        for (int shape = 0; shape < 3; ++shape) {
            vector<pair<int, int>> edges;
            for (int v = 1; v < n; ++v) {
                int p = shape == 0 ? 0 : shape == 1 ? v - 1 : (v - 1) / 2;
                edges.emplace_back(p, v);
            }
            check_tree(n, edges, {0, n - 1, n / 2, 0});
        }
    }
    vector<pair<int, int>> deep;
    for (int v = 1; v < 120; ++v) deep.emplace_back(v - 1, v);
    for (int v = 120; v < 130; ++v) deep.emplace_back(v - 20, v);
    check_tree(130, deep, {0, 60, 119, 0});
    vector<pair<int, int>> line;
    for (int v = 1; v <= 65; ++v) line.emplace_back(v - 1, v);
    check_tree(66, line, {0, 1, 65, 64});

    for (int height : {8, 9, 32, 33, 48, 64, 65}) {
        vector<pair<int, int>> edges;
        for (int i = 1; i <= height; ++i) edges.emplace_back(i - 1, i);
        for (int i = height + 1; i < height + 19; ++i) edges.emplace_back(i, height / 2);
        check_tree(height + 19, edges, {0, height / 2, height, height + 1, 0});
    }

    int n = 200003;
    JumpOnTree path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    for (int root : {0, n - 1, n / 2}) {
        path.build(root);
        const auto saved = path;
        for (int i = 0; i < n; ++i) {
            int j = n - 1 - i, k = abs(i - j);
            int x = min(i, j), y = max(i, j);
            assert(saved.depth[i] == abs(i - root));
            assert(saved.ancestor(i, abs(i - root)) == root);
            assert(saved.ancestor(i, INT_MIN) == -1);
            assert(saved.lca(i, j) == clamp(root, x, y));
            assert(saved.dist(i, j) == k);
            assert(saved.jump(i, j, INT_MIN) == -1);
            assert(saved.jump(i, j, k / 2) == n / 2);
            assert(saved.jump(i, j, k) == j);
            assert(saved.jump(i, j, k + 1) == -1);
        }
    }

    mt19937 rng(188);
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % 25;
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        vector<pair<int, int>> edges;
        for (int v = 1; v < n; ++v) edges.emplace_back(order[rng() % v], order[v]);
        shuffle(edges.begin(), edges.end(), rng);
        check_tree(n, edges, {int(rng() % n), int(rng() % n)});
    }
}

int main() {
    self_check();
}
