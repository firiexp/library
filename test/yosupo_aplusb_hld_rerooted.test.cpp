#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../util/basic/fastio.cpp"
#include "../tree/path/hld.cpp"
#include "../datastructure/segmenttree/lazysegtree.cpp"

struct SumAdd {
    using T = array<ll, 2>;
    using L = ll;
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L x) { return {a[0] + a[1] * x, a[1]}; }
    static L h(L a, L b) { return a + b; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
};

inline void check_rebuild() {
    vector<pair<int, int>> edges;
    for (int i = 1; i <= 5; ++i) edges.emplace_back(i, 0);
    HeavyLightDecomposition forest(10, edges, {0, 6, 7, 8, 9});
    assert(forest.jump(2, 5, 2) == 5 && forest.jump(2, 5, 3) == -1);
    assert(forest.jump(2, 5, INT_MIN) == -1 && forest.jump(1, 1, -1) == -1);
    forest.add_edge(6, 4);
    forest.add_edge(7, 6);
    auto copy = forest;
    edges.emplace_back(6, 4);
    edges.emplace_back(7, 6);
    vector<int> roots{8, 9, 7};
    copy.build(roots);
    forest.add_edge(8, 1);
    forest.add_edge(9, 8);
    forest.build(9);
    HeavyLightDecomposition expected(10, edges, roots);
    assert(copy.id == expected.id && copy.tree_id == expected.tree_id);
    assert(copy.par == expected.par && copy.id_inv == expected.id_inv);
    assert(copy.jump(1, 8, 0) == -1 && copy.component_root(3) == 7);
    assert(forest.component_root(0) == 9 && forest.component_root(7) == 9);
    assert(forest.jump(9, 7, 4) == 4 && forest.jump(9, 7, 6) == 7);
    assert(forest.jump(9, 7, 7) == -1 && forest.jump(9, 7, INT_MAX) == -1);
    forest.build(0);
    assert(forest.jump(9, 7, 6) == 7 && forest.jump(9, 7, 7) == -1);
    assert(forest.head(1) == 0 && forest.head(4) == 4);
    assert(forest.chain.size() == 10 && forest.id_inv[0] == 0);
    for (int v = 0; v < 10; ++v) assert(forest.tree_id[v] == 0);
    HeavyLightDecomposition isolated(1000);
    vector<int> single(1000);
    iota(single.rbegin(), single.rend(), 0);
    isolated.build(single);
    for (int v = 0; v < 1000; ++v) {
        assert(isolated.component_root(v) == v && isolated.head(v) == v);
        assert(isolated.id[v] == 999 - v && isolated.parent(v) == -1);
        assert(isolated.jump(v, v, 0) == v && isolated.jump(v, v, 1) == -1);
    }
}

inline void self_check() {
    check_rebuild();
    HeavyLightDecomposition empty(0);
    empty.build({});
    HeavyLightDecomposition tree(3);
    tree.add_edge(0, 1);
    tree.add_edge(1, 2);
    tree.build({2});
    assert(tree.parent(2) == -1 && tree.component_root(0) == 2);
    tree.build({});
    assert(tree.parent(0) == -1 && tree.component_root(2) == 0);
    tree.build({1});
    assert(tree.parent(0) == 1 && tree.parent(2) == 1);
    mt19937 rng(155);
    for (int tc = 0; tc < 350; ++tc) {
        int n = 1 + rng() % 28;
        HeavyLightDecomposition hld(n);
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            if (tc % 2 && rng() % 4 == 0) continue;
            int p = tc % 5 == 0 ? v - 1 : tc % 5 == 1 ? 0 : rng() % v;
            hld.add_edge(p, v);
            g[p].push_back(v);
            g[v].push_back(p);
        }
        vector<int> seen(n), roots;
        for (int v = 0; v < n; ++v) if (!seen[v]) {
            vector<int> component{v};
            seen[v] = 1;
            for (int i = 0; i < (int)component.size(); ++i) {
                for (int u : g[component[i]]) if (!seen[u]) {
                    seen[u] = 1;
                    component.push_back(u);
                }
            }
            roots.push_back(component[rng() % component.size()]);
        }
        shuffle(roots.begin(), roots.end(), rng);
        hld.build(roots);
        auto ids = hld.id, parents = hld.par, depths = hld.dep;
        const auto& index = hld;
        vector<ll> values(n), edge_values(n);
        LazySegmentTree<SumAdd> seg(n), edges(n);
        for (int i = 0; i < n; ++i) edges.set_raw(i, {0, 1});
        edges.build();
        for (int v = 0; v < n; ++v) seg.set_raw(hld.id[v], {0, 1});
        seg.build();
        for (int root = 0; root < n; ++root) {
            vector<int> parent(n, -2), depth(n), order{root};
            parent[root] = -1;
            for (int i = 0; i < (int)order.size(); ++i) {
                int v = order[i];
                for (int u : g[v]) if (u != parent[v]) {
                    parent[u] = v;
                    depth[u] = depth[v] + 1;
                    order.push_back(u);
                }
            }
            for (int v : order) {
                vector<int> expected, actual;
                for (int u : order) {
                    int x = u;
                    while (x != -1 && x != v) x = parent[x];
                    if (x == v) expected.push_back(u);
                }
                int calls = 0, previous = -1;
                index.rerooted_subtree(v, root, [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n && previous <= l);
                    previous = r;
                    ++calls;
                    for (int i = l; i < r; ++i) actual.push_back(hld.id_inv[i]);
                });
                sort(expected.begin(), expected.end());
                sort(actual.begin(), actual.end());
                assert(actual == expected && 1 <= calls && calls <= 2);
                ll add = int(rng() % 11) - 5;
                index.rerooted_subtree(v, root, [&](int l, int r) { seg.apply(l, r, add); });
                for (int u : expected) values[u] += add;
                ll sum = 0, oracle = 0;
                index.rerooted_subtree(v, root, [&](int l, int r) { sum += seg.query(l, r)[0]; });
                for (int u : expected) oracle += values[u];
                assert(sum == oracle);
                vector<int> want, got;
                for (int u : expected)
                    if (u != v) want.push_back(hld.edge_index(u, parent[u]));
                sort(want.begin(), want.end());
                calls = 0;
                previous = -1;
                index.rerooted_subtree(v, root, [&](int l, int r) {
                    assert(0 <= l && l < r && r <= n && previous <= l);
                    previous = r;
                    ++calls;
                    for (int i = l; i < r; ++i) got.push_back(i);
                    edges.apply(l, r, add);
                }, true);
                assert(calls <= 2 && got == want);
                for (int i : want) edge_values[i] += add;
                for (int u : order) {
                    int a = u, b = v;
                    while (depth[a] > depth[b]) a = parent[a];
                    while (depth[b] > depth[a]) b = parent[b];
                    while (a != b) { a = parent[a]; b = parent[b]; }
                    assert(index.rerooted_lca(u, v, root) == a);
                }
            }
        }
        for (int i = 0; i < n; ++i) assert(edges.query(i, i + 1)[0] == edge_values[i]);
        assert(hld.id == ids && hld.par == parents && hld.dep == depths);
        for (int v = 0; v < n; ++v) assert(seg.query(hld.id[v], hld.id[v] + 1)[0] == values[v]);
    }
}

int main() {
    HeavyLightDecomposition hld(5);
    hld.add_edge(0, 1);
    hld.add_edge(1, 2);
    hld.add_edge(0, 3);
    hld.build({0, 4});
    vector<pair<int, int>> intervals;
    auto collect = [&](int l, int r) { intervals.emplace_back(l, r); };
    hld.rerooted_subtree(4, 4, collect, true);
    assert(intervals.empty());
    hld.rerooted_subtree(0, 2, collect, true);
    assert(intervals.size() == 1 && intervals[0] == make_pair(3, 4));
    HeavyLightDecomposition forest(10, {{1, 2}, {2, 3}, {3, 4}, {2, 5}, {1, 6}, {6, 7}, {7, 8}}, {0, 1, 9});
    auto check = [&](int v, int root, bool edge, [[maybe_unused]] const vector<pair<int, int>> &expected) {
        intervals.clear();
        forest.rerooted_subtree(v, root, collect, edge);
        assert(intervals == expected);
    };
    check(2, 5, false, {{1, 5}, {6, 9}});
    check(2, 5, true, {{2, 5}, {6, 9}});
    check(1, 4, false, {{1, 2}, {6, 9}});
    check(6, 8, true, {{2, 7}});
    check(1, 8, true, {{2, 6}});
    check(6, 4, false, {{6, 9}});
    check(1, 1, true, {{2, 9}});
    self_check();
}
