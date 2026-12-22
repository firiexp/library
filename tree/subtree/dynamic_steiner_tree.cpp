#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_DYNAMIC_STEINER_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_DYNAMIC_STEINER_TREE_CPP

#include "../path/lca.cpp"
#include "../../datastructure/ordered_set/fast_set.cpp"

class DynamicSteinerTree {
    LCA tree;
    FastSet active;
    int edges = 0, count = 0, first = -1, last = -1;

    int common_depth(int u, int v) const {
        return tree.depth[tree.lca(u, v)];
    }

    int added_edges(int v, int l, int r) const {
        if (l == -1 && r == -1) return 0;
        if (l != -1 && r != -1) {
            return tree.depth[v] - max(common_depth(v, tree.vs[l]), common_depth(v, tree.vs[r]));
        }
        int near = tree.vs[l == -1 ? r : l];
        int far = tree.vs[l == -1 ? last : first];
        int d = common_depth(v, near);
        return tree.depth[v] - d + max(0, common_depth(near, far) - d);
    }

public:
    explicit DynamicSteinerTree(const vector<vector<int>> &graph)
        : tree(graph), active(tree.vs.size()) {}

    void set_active(int v, bool selected) {
        assert(0 <= v && v < tree.n);
        int id = tree.id[v];
        if (active.contains(id) == selected) return;
        int others = selected ? count : count - 1;
        int l = first, r = last;
        if (id < first) {
            l = -1;
            r = first;
        } else if (id > last) {
            l = last;
            r = -1;
        } else if (id == first || id == last || others > 2) {
            l = id == first ? -1 : active.prev(id - 1);
            r = id == last ? -1 : active.next(id + 1);
        }
        int delta = added_edges(v, l, r);
        if (selected) {
            edges += delta;
            active.insert(id);
            ++count;
            if (l == -1) first = id;
            if (r == -1) last = id;
        } else {
            edges -= delta;
            active.erase(id);
            --count;
            if (l == -1) first = r;
            if (r == -1) last = l;
        }
    }

    int edge_count() const { return edges; }
};

#endif

/**
 * @brief 木の頂点部分集合を結ぶ最小部分木の辺の数
 */
