#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/centroid/centroid_decomposition_query_helper.cpp"
#include "../tree/centroid/range_contour_sum.cpp"

inline void check(int n, int mode, mt19937 &rng) {
    vector<vector<int>> g(n), distance(n, vector<int>(n, -1));
    vector<pair<int, int>> edges;
    for (int i = 1; i < n; ++i) {
        int p = mode == 0 ? i - 1 : mode == 1 ? 0 : mode == 2 ? rng() % i : (i - 1) / (mode - 1);
        if (mode == 6) p = i <= n / 2 ? i - 1 : i - n / 2;
        if (mode == 7) p = min(i - 1, n / 3);
        edges.emplace_back(i, p);
        g[p].push_back(i);
        g[i].push_back(p);
    }
    for (int v = 0; v < n; ++v) {
        vector<int> queue{v};
        distance[v][v] = 0;
        for (int i = 0; i < (int)queue.size(); ++i) {
            int x = queue[i];
            for (int u : g[x]) {
                if (distance[v][u] != -1) continue;
                distance[v][u] = distance[v][x] + 1;
                queue.push_back(u);
            }
        }
    }
    CentroidDecompositionQueryHelper helper(n);
    helper.G = g;
    CentroidDecompositionQueryHelper borrowed(n);
    auto flipped = g;
    for (auto &neighbors : flipped) reverse(neighbors.begin(), neighbors.end());
    borrowed.G = flipped;
    for (int start : {0, n - 1, int(rng() % n), 0}) {
        int root = helper.build(start);
        int borrowed_root = borrowed.build_from(vector<vector<int>>(g), start);
        assert(borrowed_root == root);
        assert(borrowed.path == helper.path && borrowed.dist == helper.dist);
        assert(borrowed.tree == helper.tree && borrowed.G == flipped);
        auto path = std::move(helper.path), dist = std::move(helper.dist);
        auto tree = helper.tree;
        auto parent = helper.parent, depth = helper.depth;
        assert(helper.build(start) == root);
        assert(path == helper.path && dist == helper.dist && tree == helper.tree);
        assert(parent == helper.parent && depth == helper.depth);
        assert(helper.parent[root] == -1 && helper.depth[root] == 0);
        int edge_count = 0;
        for (int v = 0; v < n; ++v) {
            assert(path[v].front() == v && path[v].back() == root);
            assert(path[v].size() == dist[v].size());
            assert(int(path[v].size()) == helper.depth[v] + 1);
            for (int i = 0; i < (int)path[v].size(); ++i) {
                assert(dist[v][i] == distance[v][path[v][i]]);
                if (i > 0) assert(helper.parent[path[v][i - 1]] == path[v][i]);
            }
            for (int child : tree[v]) {
                assert(helper.parent[child] == v && helper.depth[child] == helper.depth[v] + 1);
                ++edge_count;
            }
        }
        assert(edge_count == n - 1);
    }
    auto owned = CentroidDecompositionQueryHelper(n);
    owned.G = flipped;
    int owned_root = owned.build();
    int rebuilt_root = borrowed.build();
    assert(rebuilt_root == owned_root);
    assert(borrowed.path == owned.path && borrowed.dist == owned.dist && borrowed.tree == owned.tree);
    vector<long long> values(n);
    for (auto &x : values) x = (int)(rng() % 21) - 10;
    RangeContourSum solver(vector<vector<int>>(g), values);
    shuffle(edges.begin(), edges.end(), rng);
    for (auto &[u, v] : edges) if (rng() & 1) swap(u, v);
    RangeContourSum from_edges(edges, values);
    for (int step = 0; step < 200; ++step) {
        int v = rng() % n;
        if (step % 3 == 0) {
            long long x = (int)(rng() % 21) - 10;
            solver.add(v, x);
            from_edges.add(v, x);
            values[v] += x;
        }
        int l = (int)(rng() % (n + 10)) - 5;
        int r = (int)(rng() % (n + 10)) - 5;
        if (step % 20 == 0) l = INT_MIN, r = INT_MAX;
        long long expected = 0;
        for (int u = 0; u < n; ++u)
            if (l <= distance[v][u] && distance[v][u] < r) expected += values[u];
        assert(solver.query(v, l, r) == expected);
        assert(from_edges.query(v, l, r) == expected);
        assert(solver.query(v, 0, 1) == values[v]);
        assert(from_edges.query(v, 0, 1) == values[v]);
    }
}

int main() {
    RangeContourSum empty(vector<vector<int>>{}, {});
    RangeContourSum empty_edges(vector<pair<int, int>>{}, {});
    vector<pair<int, int>> path{{0, 1}, {1, 2}};
    RangeContourSum extremes(path, {LLONG_MAX, 1, LLONG_MIN});
    assert(extremes.query(0, INT_MIN, INT_MAX) == 0);
    assert(extremes.query(1, 1, INT_MAX) == -1);
    assert(extremes.query(2, 0, 1) == LLONG_MIN);
    extremes.add(1, -1);
    assert(extremes.query(0, INT_MIN, 2) == LLONG_MAX);
    assert(extremes.query(2, 1, 3) == LLONG_MAX);
    assert(extremes.query(1, INT_MIN, INT_MAX) == -1);
    CentroidDecompositionQueryHelper empty_helper(0);
    assert(empty_helper.build() == -1 && empty_helper.build() == -1);
    int empty_root = empty_helper.build_from({});
    assert(empty_root == -1 && empty_helper.path.size() == 0 && empty_helper.dist.size() == 0);
    mt19937 rng(20261010);
    for (int n : {1, 2, 3, 63, 64, 65, 100})
        for (int mode = 0; mode < 6; ++mode) check(n, mode, rng);
    for (int n : {127, 128, 129, 257, 513})
        for (int mode : {0, 1, 2, 6, 7}) check(n, mode, rng);
    for (int tc = 0; tc < 500; ++tc) check(1 + rng() % 50, 2, rng);
}
