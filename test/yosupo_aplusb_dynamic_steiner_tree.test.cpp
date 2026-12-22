#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/subtree/dynamic_steiner_tree.cpp"

void add_edge(vector<vector<int>> &g, int a, int b) {
    g[a].push_back(b);
    g[b].push_back(a);
}

void random_check() {
    mt19937 rng(806);
    for (int tc = 0; tc < 5000; ++tc) {
        int n = 1 + rng() % 30;
        vector<vector<int>> g(n);
        vector<int> parent(n);
        for (int i = 1; i < n; ++i) {
            parent[i] = rng() % i;
            add_edge(g, i, parent[i]);
        }
        DynamicSteinerTree tree(g);
        vector<int> active(n);
        assert(tree.edge_count() == 0);
        for (int q = 0; q < 100; ++q) {
            int v = rng() % n;
            active[v] = rng() % 2;
            tree.set_active(v, active[v]);
            auto count = active;
            for (int i = n - 1; i > 0; --i) count[parent[i]] += count[i];
            int expected = 0;
            for (int i = 1; i < n; ++i) expected += 0 < count[i] && count[i] < count[0];
            assert(tree.edge_count() == expected);
        }
    }
}

void subsets_check() {
    DynamicSteinerTree empty(vector<vector<int>>{});
    assert(empty.edge_count() == 0);
    vector<int> parent{-1, 0, 0, 2, 2, 3, 1, 6, 6, 8};
    int n = parent.size();
    vector<vector<int>> g(n);
    for (int i = n - 1; i > 0; --i) add_edge(g, i, parent[i]);
    DynamicSteinerTree tree(g);
    for (unsigned i = 0; i < (1u << n); ++i) {
        unsigned mask = i ^ (i >> 1);
        vector<int> count(n);
        for (int v = 0; v < n; ++v) {
            count[v] = (mask >> v) & 1;
            tree.set_active(v, count[v]);
        }
        for (int v = n - 1; v > 0; --v) count[parent[v]] += count[v];
        int expected = 0;
        for (int v = 1; v < n; ++v) expected += count[v] > 0 && count[v] < count[0];
        assert(tree.edge_count() == expected);
        auto copy = tree;
        for (int v = n - 1; v >= 0; --v) copy.set_active(v, false);
        assert(copy.edge_count() == 0 && tree.edge_count() == expected);
    }
}

void sparse_check() {
    int n = 131074;
    vector<vector<int>> g(n);
    for (int v = 1; v < n; ++v) add_edge(g, 0, v);
    DynamicSteinerTree tree(g);
    for (int mid : {2, 32, 33, 2048, 2049, 131072}) {
        tree.set_active(1, true);
        tree.set_active(n - 1, true);
        for (bool on : {true, true, false, false, true}) {
            tree.set_active(mid, on);
            assert(tree.edge_count() == 2 + on);
        }
        for (int v : {1, n - 1, mid}) tree.set_active(v, false);
        assert(tree.edge_count() == 0);
    }
}

void large_check(bool star) {
    int n = 200000;
    vector<vector<int>> g(n);
    for (int i = 1; i < n; ++i) add_edge(g, i, star ? 0 : i - 1);
    DynamicSteinerTree tree(g);
    tree.set_active(n - 1, false);
    tree.set_active(n - 1, true);
    tree.set_active(n - 1, true);
    assert(tree.edge_count() == 0);
    tree.set_active(1, true);
    assert(tree.edge_count() == (star ? 2 : n - 2));
    tree.set_active(0, true);
    assert(tree.edge_count() == (star ? 2 : n - 1));
    tree.set_active(n - 1, false);
    assert(tree.edge_count() == 1);
    for (int i = 0; i < n; ++i) tree.set_active(i, true);
    assert(tree.edge_count() == n - 1);
    for (int i = n - 1; i >= 0; --i) {
        tree.set_active(i, false);
        assert(tree.edge_count() == max(0, i - 1));
    }
}

int main() {
    random_check();
    subsets_check();
    sparse_check();
    large_check(false);
    large_check(true);
}
