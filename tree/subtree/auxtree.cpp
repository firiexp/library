#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_AUXTREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_AUXTREE_CPP

#include "../path/lca.cpp"
#include "../../datastructure/static_range/disjoint_sparse_table.cpp"

struct VirtualTree {
    int root;
    vector<int> vertices;
    vector<int> parent;
};

class AuxTree {
    LCA tree;

    void collect_marked(vector<int> &vertices) const {
        constexpr int bits = numeric_limits<unsigned>::digits;
        vector<unsigned> present((tree.vs.size() + bits - 1) / bits);
        for (int v : vertices) {
            unsigned i = tree.id[v];
            present[i / bits] |= 1u << (i % bits);
        }
        vertices.clear();
        for (int i = (int)present.size() - 1; i >= 0; --i) {
            unsigned mask = present[i];
            while (mask) {
                int bit = static_range_detail::top_bit(mask);
                vertices.push_back(tree.vs[i * bits + bit]);
                mask ^= 1u << bit;
            }
        }
    }

    void order_vertices(vector<int> &vertices) const {
        auto later = [id = tree.id.data()](int a, int b) { return id[a] > id[b]; };
        if (is_sorted(vertices.rbegin(), vertices.rend(), later)) {
            reverse(vertices.begin(), vertices.end());
        } else if (!is_sorted(vertices.begin(), vertices.end(), later)) {
            if (vertices.size() > tree.vs.size() / 512) return collect_marked(vertices);
            vertices.erase(unique(vertices.begin(), vertices.end()), vertices.end());
            sort(vertices.begin(), vertices.end(), later);
        }
        vertices.erase(unique(vertices.begin(), vertices.end()), vertices.end());
    }

public:
    explicit AuxTree(int n) : tree(n) {}
    explicit AuxTree(const vector<vector<int>>& graph, int root = 0) : tree(graph, root) {}

    void add_edge(int u, int v) {
        tree.add_edge(u, v);
    }

    void build(int root = 0) {
        tree.build(root);
    }

    int lca(int u, int v) const {
        return tree.lca(u, v);
    }

    int dist(int u, int v) const {
        return tree.dist(u, v);
    }

    VirtualTree make(vector<int> vertices) const {
        if (vertices.empty()) return {-1, {}, {}};
        assert(!tree.vs.empty());
        assert(all_of(vertices.begin(), vertices.end(), [&](int v) { return 0 <= v && v < tree.n; }));
        if (vertices.size() <= 2) {
            int u = vertices.front(), v = vertices.back();
            if (u == v) {
                vertices.resize(1);
                return {u, std::move(vertices), {-1}};
            }
            if (tree.id[u] > tree.id[v]) swap(u, v);
            int w = tree.lca(u, v);
            if (u == w) return {u, {u, v}, {-1, u}};
            return {w, {w, u, v}, {-1, w, w}};
        }

        order_vertices(vertices);
        VirtualTree res;
        size_t limit = min(size_t(tree.n), 2 * vertices.size() - 1);
        res.vertices.reserve(limit);
        res.parent.reserve(limit);
        auto &path = vertices;
        int size = 1;
        auto finish = [&](int parent) {
            res.vertices.push_back(path[--size]);
            res.parent.push_back(parent);
        };
        for (size_t i = 1; i < vertices.size(); ++i) {
            int v = vertices[i], w = tree.lca(path[size - 1], v);
            while (size >= 2 && tree.depth[path[size - 2]] >= tree.depth[w]) {
                finish(path[size - 2]);
            }
            if (path[size - 1] != w) {
                finish(w);
                path[size++] = w;
            }
            if (w != v) path[size++] = v;
        }
        while (size >= 2) finish(path[size - 2]);
        res.root = path[0];
        finish(-1);
        reverse(res.vertices.begin(), res.vertices.end());
        reverse(res.parent.begin(), res.parent.end());
        return res;
    }
};

/**
 * @brief 補助木(Aux Tree)
 */

#endif
