#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_AUXTREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_AUXTREE_CPP

#include "../path/lca.cpp"

struct VirtualTree {
    int root;
    vector<int> vertices;
    vector<int> parent;
};

class AuxTree {
    LCA tree;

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

    int distance(int u, int v) const {
        return tree.dist(u, v);
    }

    VirtualTree make(vector<int> vertices) const {
        if (vertices.empty()) return {-1, {}, {}};
        sort(vertices.begin(), vertices.end(), [&](int u, int v) { return tree.id[u] > tree.id[v]; });
        vertices.erase(unique(vertices.begin(), vertices.end()), vertices.end());

        VirtualTree res;
        vector<int> path{vertices.front()};
        auto finish = [&](int parent) {
            res.vertices.push_back(path.back());
            res.parent.push_back(parent);
            path.pop_back();
        };
        for (size_t i = 1; i < vertices.size(); ++i) {
            int v = vertices[i], w = tree.lca(path.back(), v);
            while (path.size() >= 2 && tree.depth[path[path.size() - 2]] >= tree.depth[w]) {
                finish(path[path.size() - 2]);
            }
            if (path.back() != w) {
                finish(w);
                path.push_back(w);
            }
            if (w != v) path.push_back(v);
        }
        while (path.size() >= 2) finish(path[path.size() - 2]);
        res.root = path.back();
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
