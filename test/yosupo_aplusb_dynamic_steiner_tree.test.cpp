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
    large_check(false);
    large_check(true);
}
