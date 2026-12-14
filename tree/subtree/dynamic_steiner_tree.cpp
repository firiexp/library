#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_DYNAMIC_STEINER_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_DYNAMIC_STEINER_TREE_CPP

#include "../path/lca.cpp"

class DynamicSteinerTree {
    LCA tree;
    set<int> active;
    long long tour = 0;

public:
    explicit DynamicSteinerTree(const vector<vector<int>> &graph) : tree(graph) {}

    void set_active(int v, bool selected) {
        int id = tree.id[v];
        auto it = active.lower_bound(id);
        if ((it != active.end() && *it == id) == selected) return;
        if (selected) it = active.insert(it, id);
        if (active.size() > 1) {
            int a = tree.vs[*prev(it == active.begin() ? active.end() : it)];
            auto right = next(it);
            int b = tree.vs[*(right == active.end() ? active.begin() : right)];
            long long delta = (long long)tree.dist(a, v) + tree.dist(v, b) - tree.dist(a, b);
            tour += selected ? delta : -delta;
        }
        if (!selected) active.erase(it);
    }

    int edge_count() const { return tour / 2; }
};

#endif

/**
 * @brief 木の頂点部分集合を結ぶ最小部分木の辺の数
 */
