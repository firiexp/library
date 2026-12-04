#ifndef FIRIEXP_LIBRARY_TREE_PATH_LCA_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_LCA_CPP

#include "../../datastructure/static_range/sparsetable.cpp"

class LCA {
    struct MinParent {
        using T = int;
        static int f(int a, int b) { return min(a, b); }
    };
    SparseTable<MinParent> table;
    vector<int> preorder;

public:
    int n;
    vector<vector<int>> G;
    vector<int> vs, depth, id;

    explicit LCA(int n) : n(n), G(n), depth(n), id(n) {}

    explicit LCA(const vector<vector<int>>& graph, int root = 0)
        : n(graph.size()), G(graph), depth(n), id(n) {
        build(root);
    }

    void add_edge(int a, int b) {
        G[a].emplace_back(b);
        G[b].emplace_back(a);
    }

    void eulertour(int root = 0) {
        vs.clear();
        if (n == 0) return;
        vs.reserve(2 * size_t(n) - 1);
        fill(id.begin(), id.end(), -1);
        id[root] = depth[root] = 0;
        vs.push_back(root);
        vector<pair<int, int>> stack{{root, 0}};
        while (!stack.empty()) {
            auto& [v, next] = stack.back();
            if (next == (int)G[v].size()) {
                stack.pop_back();
                if (!stack.empty()) vs.push_back(stack.back().first);
                continue;
            }
            int u = G[v][next++];
            if (id[u] != -1) continue;
            id[u] = vs.size();
            depth[u] = depth[v] + 1;
            vs.push_back(u);
            stack.emplace_back(u, 0);
        }
    }

    void build(int root = 0) {
        eulertour(root);
        if (n == 0) return;
        preorder.resize(n);
        preorder[root] = 0;
        vector<int> parent_id;
        parent_id.reserve(n - 1);
        for (int i = 1; i < (int)vs.size(); ++i) {
            if (id[vs[i]] != i) continue;
            parent_id.push_back(id[vs[i - 1]]);
            preorder[vs[i]] = parent_id.size();
        }
        table.build(parent_id);
    }

    int lca(int u, int v) const {
        if (u == v) return u;
        int a = preorder[u], b = preorder[v];
        if (a > b) swap(a, b);
        return vs[table.query(a, b)];
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (depth[u] - depth[w]) + (depth[v] - depth[w]);
    }
};

/**
 * @brief 最近共通祖先(LCA)
 */

#endif
