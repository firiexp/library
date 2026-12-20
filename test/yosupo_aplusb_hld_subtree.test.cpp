#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/path/hld.cpp"

int main() {
    HeavyLightDecomposition(0, {}).build({});
    vector<pair<int, int>> edges{{2, 3}, {4, 1}, {0, 2}, {2, 4}};
    HeavyLightDecomposition forest(7, edges);
    forest.build({1, 6, 5});
    assert((forest.par == vector<int>{2, -1, 4, 2, 1, -1, -1}));
    assert((forest.tree_id == vector<int>{0, 0, 0, 0, 0, 2, 1}));
    assert(forest.jump(0, 3, 1) == 2 && forest.jump(4, 6, 0) == -1);
    forest.build({5, 0, 6});
    assert((forest.par == vector<int>{-1, 4, 0, 2, 2, -1, -1}));
    assert(forest.sub_size[4] == 2 && forest.head[1] == 0);
    forest.add_edge(3, 5);
    forest.add_edge(6, 1);
    forest.build({6});
    assert(forest.jump(5, 6, 4) == 1 && forest.lca(0, 5) == 2);
    assert(forest.sub_size[2] == 4 && forest.sub_size[6] == 7);
    vector<vector<int>> children{{}, {4}, {3, 0}, {}, {2}};
    HeavyLightDecomposition directed(children);
    directed.build({1});
    assert(directed.jump(3, 1, 2) == 4 && directed.sub_size[2] == 3);
    mt19937 rng(20261003);
    for (int n = 1; n <= 70; ++n) {
        HeavyLightDecomposition tree(n);
        vector<int> parent(n, -1);
        for (int v = 1; v < n; ++v) {
            parent[v] = rng() % v;
            tree.add_edge(parent[v], v);
        }
        tree.build();
        const auto &hld = tree;
        vector<int> at(n);
        for (int v = 0; v < n; ++v) at[hld.id[v]] = v;
        auto collect = [&](int l, int r) { return vector<int>(at.begin() + l, at.begin() + r); };
        auto count = [](int l, int r) { return r - l; };
        for (int root = 0; root < n; ++root) {
            vector<int> expected;
            for (int v = 0; v < n; ++v) {
                int u = v;
                while (u != -1 && u != root) u = parent[u];
                if (u == root) expected.push_back(v);
            }
            auto actual = hld.subtree_query(root, collect);
            static_assert(is_same_v<decltype(actual), vector<int>>);
            sort(actual.begin(), actual.end());
            assert(actual == expected);
            assert(hld.subtree_query(root, count) == int(expected.size()));
            expected.erase(find(expected.begin(), expected.end(), root));
            actual = hld.subtree_query(root, collect, true);
            sort(actual.begin(), actual.end());
            assert(actual == expected);
            assert(hld.subtree_query(root, count, true) == int(expected.size()));
            hld.apply_subtree(root, [&](int l, int r) { assert(r - l == (int)expected.size() + 1); });
            hld.apply_subtree(root, [&](int l, int r) { assert(r - l == (int)expected.size()); }, true);
        }
        auto ref = [&](int, int) -> const vector<int> & { return at; };
        static_assert(is_same_v<decltype(hld.subtree_query(0, ref)), const vector<int> &>);
        static_assert(is_same_v<decltype(hld.subtree_query(0, ref, true)), const vector<int> &>);
        assert(&hld.subtree_query(0, ref) == &at);
        assert(&hld.subtree_query(0, ref, true) == &at);
    }
}
