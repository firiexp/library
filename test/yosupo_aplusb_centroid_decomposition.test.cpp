#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/centroid/centroid_decomposition.cpp"
#include "../tree/centroid/centroid_decomposition_query_helper.cpp"

inline void check(const CentroidDecomposition &cd, int c, int p, vector<bool> component,
           const vector<int> &depth) {
    assert(component[c] && cd.parent[c] == p);
    int n = count(component.begin(), component.end(), true);
    component[c] = false;
    for (int child : cd.children[c]) {
        assert(component[child]);
        vector<bool> part(cd.n);
        vector<int> queue{child};
        part[child] = true;
        for (int i = 0; i < (int)queue.size(); ++i) {
            for (int u : cd.G[queue[i]]) {
                if (component[u] && !part[u]) {
                    part[u] = true;
                    queue.push_back(u);
                }
            }
        }
        assert(2 * (int)queue.size() <= n);
        if (2 * (int)queue.size() == n)
            for (int u : queue) assert(depth[c] < depth[u]);
        for (int u : queue) component[u] = false;
        check(cd, child, c, part, depth);
    }
    assert(count(component.begin(), component.end(), true) == 0);
}

inline void check_root(CentroidDecomposition &cd, int start) {
    int root = cd.build(start);
    assert(root == cd.root && cd.G.size() == size_t(cd.n) && cd.children.size() == size_t(cd.n));
    vector<int> depth(cd.n, -1), order{start};
    depth[start] = 0;
    for (int i = 0; i < cd.n; ++i) {
        int v = order[i];
        for (int u : cd.G[v]) if (depth[u] < 0) {
            depth[u] = depth[v] + 1;
            order.push_back(u);
        }
    }
    check(cd, root, -1, vector<bool>(cd.n, true), depth);
    CentroidDecompositionQueryHelper helper(cd.n);
    int other = helper.build_from(cd.G, start);
    assert(other == root && helper.parent == cd.parent && helper.tree == cd.children);
}

int main() {
    CentroidDecomposition empty(0);
    int root = empty.build();
    assert(root == -1 && empty.root == -1 && empty.children.empty() && empty.parent.empty());

    for (int code = 0; code < 720; ++code) {
        CentroidDecomposition cd(7);
        int x = code;
        for (int i = 1; i < cd.n; ++i) {
            cd.add_edge(i, x % i);
            x /= i;
        }
        for (int v = 0; v < cd.n; ++v) check_root(cd, v);
    }
    mt19937 rng(736);
    for (int n = 1; n <= 50; ++n) {
        for (int trial = 0; trial < 20; ++trial) {
            CentroidDecomposition cd(n);
            for (int i = 1; i < n; ++i) cd.add_edge(i, trial ? rng() % i : 0);
            for (int start : {0, n - 1, int(rng() % n)}) check_root(cd, start);
        }
    }
    CentroidDecomposition star(5);
    for (int v : {2, 3, 1, 4}) star.add_edge(0, v);
    const vector<int> expected = {4, 1, 3, 2};
    for (int r : {0, 1, 4, 0}) {
        root = star.build(r);
        assert(root == 0);
        if (r == 0) assert(equal(expected.begin(), expected.end(), star.children[0].begin(), star.children[0].end()));
    }

    CentroidDecomposition forest(4);
    forest.add_edge(0, 1);
    forest.add_edge(2, 3);
    root = forest.build();
    assert(root == 0 && forest.parent[1] == 0);
    root = forest.build(3);
    assert(root == 3 && forest.parent[2] == 3 && forest.children[0].empty() && forest.parent[1] == -1);
    CentroidDecompositionQueryHelper helper(4);
    for (int start : {0, 3, 1}) {
        root = helper.build_from(forest.G, start);
        assert(root == start && helper.depth[start ^ 1] == 1);
        for (int v : {start ^ 2, start ^ 3}) {
            assert(helper.depth[v] == -1 && helper.parent[v] == -1);
            assert(helper.tree[v].empty() && helper.path[v].empty() && helper.dist[v].empty());
        }
    }

    auto old = forest;
    forest.add_edge(0, 3);
    check_root(forest, 3);
    assert(forest.G[0].size() == 2 && forest.G[0].front() == 1 && forest.G[0].back() == 3);
    assert(old.G[0].size() == 1 && old.G[0][0] == 1);
    assert(old.children[1].empty());
    for (int n : {49, 64, 129, 256, 511}) {
        vector<vector<int>> g(n);
        vector<int> id(n);
        iota(id.begin(), id.end(), 0);
        shuffle(id.begin(), id.end(), rng);
        CentroidDecomposition cd(n);
        for (int i = 1; i < n; ++i) {
            int a = id[i], b = id[i % 3 ? i - 1 : rng() % i];
            cd.add_edge(a, b);
            g[a].push_back(b);
            g[b].push_back(a);
        }
        check_root(cd, id[0]);
        for (int v = 0; v < n; ++v)
            assert(equal(g[v].begin(), g[v].end(), cd.G[v].begin(), cd.G[v].end()));
        check_root(cd, id.back());
    }
    int n = 200000;
    CentroidDecomposition path(n);
    for (int i = 1; i < n; ++i) path.add_edge(i - 1, i);
    root = path.build();
    assert(root == n / 2 - 1);
    root = path.build(n - 1);
    assert(root == n / 2);
    for (int v = 0; v < n; ++v) {
        int depth = 0;
        for (int u = v; u != -1; u = path.parent[u]) {
            ++depth;
            assert(depth <= 18);
        }
    }
}
