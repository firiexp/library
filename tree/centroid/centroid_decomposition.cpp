#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_CPP

namespace centroid_decomposition_detail {
struct Builder {
    const vector<vector<int>> &graph;
    vector<vector<int>> &tree;
    vector<int> &parent, &sz;
    vector<char> &used;
    vector<int> *depth = nullptr;
    vector<int> dfs_parent{}, order{};

    int build(int start, vector<pair<int, int>> *edges = nullptr) {
        for (auto &row : tree) row.clear();
        fill(parent.begin(), parent.end(), -1);
        fill(used.begin(), used.end(), 0);
        if (graph.empty()) return -1;
        dfs_parent.resize(graph.size());
        order.reserve(graph.size());
        int total = dfs_size(start);
        if (edges) {
            edges->reserve(total - 1);
            for (int i = 1; i < total; ++i) {
                int v = order[i];
                edges->emplace_back(dfs_parent[v], v);
            }
        }
        return decompose(start, -1, 0, total);
    }

private:
    int dfs_size(int v) {
        order.clear();
        order.push_back(v);
        dfs_parent[v] = -1;
        for (int i = 0; i < (int)order.size(); ++i) {
            int x = order[i];
            sz[x] = 1;
            for (int u : graph[x]) {
                if (u == dfs_parent[x] || used[u]) continue;
                dfs_parent[u] = x;
                order.push_back(u);
            }
        }
        for (int i = (int)order.size() - 1; i > 0; --i)
            sz[dfs_parent[order[i]]] += sz[order[i]];
        return sz[v];
    }

    int find_centroid(int v, int p, int half) {
        while (true) {
            int next = -1;
            for (int u : graph[v]) {
                if (u != p && !used[u] && sz[u] > half) {
                    next = u;
                    break;
                }
            }
            if (next == -1) return v;
            p = v;
            v = next;
        }
    }

    int decompose(int start, int p, int dep, int total) {
        int centroid = find_centroid(start, -1, total / 2);
        used[centroid] = 1;
        parent[centroid] = p;
        if (depth) (*depth)[centroid] = dep;
        for (int u : graph[centroid]) {
            if (used[u]) continue;
            int child = decompose(u, centroid, dep + 1, dfs_size(u));
            tree[centroid].push_back(child);
        }
        return centroid;
    }
};
}

struct CentroidDecomposition {
    int n, root = -1;
    vector<vector<int>> G, children;
    vector<int> parent;

    explicit CentroidDecomposition(int n) : n(n), G(n), children(n), parent(n, -1) {}

    void add_edge(int u, int v) {
        G[u].push_back(v);
        G[v].push_back(u);
    }

    int build(int start = 0) {
        vector<int> sz(n);
        vector<char> used(n);
        centroid_decomposition_detail::Builder builder{G, children, parent, sz, used};
        return root = builder.build(start);
    }
};

#endif

/**
 * @brief 重心分解(Centroid Decomposition)
 */
