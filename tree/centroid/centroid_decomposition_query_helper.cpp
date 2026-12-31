#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_QUERY_HELPER_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_CENTROID_DECOMPOSITION_QUERY_HELPER_CPP

#include "centroid_decomposition.cpp"

struct CentroidDecompositionQueryHelper {
    using Rows = centroid_decomposition_detail::Rows<size_t>;

    int n, root;
    vector<vector<int>> G;
    centroid_decomposition_detail::Graph tree;
    Rows path, dist;
    vector<int> parent, depth;

    explicit CentroidDecompositionQueryHelper(int n)
        : n(n), root(-1), G(n), path(n), dist(n), parent(n, -1), depth(n) {}

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        G[u].push_back(v);
        G[v].push_back(u);
    }

    int build(int start = 0) {
        return build_from(G, start);
    }

    template<class Graph = vector<vector<int>>>
    int build_from(const Graph &graph, int start = 0) {
        assert((int)graph.size() == n && (n == 0 || (0 <= start && start < n)));
        fill(depth.begin(), depth.end(), -1);
        vector<pair<int, int>> edges;
        root = centroid_decomposition_detail::build_tree(graph, start, tree, parent, &depth, &edges);
        path.offset.resize(size_t(n) + 1);
        for (int v = 0; v < n; ++v)
            path.offset[v + 1] = path.offset[v] + (depth[v] + 1);
        dist.offset = path.offset;
        path.values.resize(path.offset.back());
        dist.values.assign(path.offset.back(), n - 1);
        for (int v = 0; v < n; ++v) {
            if (depth[v] == -1) continue;
            size_t i = path.offset[v];
            dist.values[i] = 0;
            for (int c = v; c != -1; c = parent[c]) path.values[i++] = c;
        }
        for (auto it = edges.rbegin(); it != edges.rend(); ++it) relax(it->second, it->first);
        for (auto [p, v] : edges) relax(p, v);
        return root;
    }

private:
    void relax(int from, int to) {
        int count = min(depth[from], depth[to]) + 1;
        const int *src = dist.values.data() + dist.offset[from + 1] - count;
        int *dst = dist.values.data() + dist.offset[to + 1] - count;
        for (int i = 0; i < count; ++i) dst[i] = min(dst[i], src[i] + 1);
    }
};

/**
 * @brief 重心分解クエリ補助(Centroid Query Helper)
 */

#endif
