#ifndef FIRIEXP_LIBRARY_GRAPH_BASIC_CYCLE_DETECTION_UNDIRECTED_CPP
#define FIRIEXP_LIBRARY_GRAPH_BASIC_CYCLE_DETECTION_UNDIRECTED_CPP

struct CycleDetectionUndirectedResult {
    vector<int> vertices;
    vector<int> edge_ids;
};

inline CycleDetectionUndirectedResult cycle_detection_undirected(const vector<pair<int, int>> &edges, int n) {
    assert(n >= 0 && (n || edges.empty()));
    if (edges.empty()) return {};
    int m = min(size_t(n), edges.size());
    constexpr unsigned none = ~0u;
    struct Vertex { unsigned first = none; int depth = -1; };
    vector<Vertex> nodes(n);
    vector<unsigned> next;
    next.reserve(size_t(m) * 2);
    for (int i = 0; i < m; ++i) {
        auto [u, v] = edges[i];
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return {{u}, {i}};
        next.push_back(nodes[u].first);
        next.push_back(nodes[v].first);
        nodes[u].first = 2u * i;
        nodes[v].first = 2u * i + 1;
    }

    vector<int> path, ids;
    path.reserve(size_t(m) + 1);
    ids.reserve(m);
    for (int root = 0; root < n; ++root) {
        if (nodes[root].first == none) continue;
        path.push_back(root);
        nodes[root].depth = 0;
        while (!path.empty()) {
            int v = path.back();
            unsigned i = nodes[v].first;
            if (i == none) {
                path.pop_back();
                if (!ids.empty()) ids.pop_back();
                continue;
            }
            nodes[v].first = next[i];
            int id = int(i / 2);
            if (!ids.empty() && ids.back() == id) continue;
            auto [a, b] = edges[id];
            int to = v ^ a ^ b;
            ids.push_back(id);
            int depth = nodes[to].depth;
            if (depth >= 0) {
                return {{path.begin() + depth, path.end()}, {ids.begin() + depth, ids.end()}};
            }
            nodes[to].depth = path.size();
            path.push_back(to);
        }
    }
    return {};
}

#endif

/**
 * @brief 無向閉路検出(Undirected Cycle Detection)
 */
