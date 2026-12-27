#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_CYCLE_DETECTION_DIRECTED_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_CYCLE_DETECTION_DIRECTED_CPP

#include "../internal/csr.cpp"

struct CycleDetectionDirectedResult {
    vector<int> vertices;
    vector<int> edge_ids;
};

namespace cycle_detection_directed_detail {
inline int destination(int to) { return to; }
inline int destination(pair<int, int> edge) { return edge.first; }

template<bool Vertices, bool Edges, class Next, class Read>
CycleDetectionDirectedResult find_cycle(int n, Next next, Read read) {
    constexpr unsigned done = ~0u;
    unique_ptr<unsigned[]> cursor(new unsigned[size_t(n) * 2]);
    fill_n(cursor.get(), n, 0u);
    unsigned* path = cursor.get() + n;
    int depth = 0;
    for (int root = 0; root < n; ++root) {
        if (cursor[root]) continue;
        int v = root;
        unsigned i = 0;
        while (true) {
            i = next(v, i);
            if (!i) {
                cursor[v] = done;
                if (!depth) break;
                v = path[--depth];
                i = cursor[v];
                continue;
            }
            int to = destination(read(v, i));
            assert(0 <= to && to < n);
            if (cursor[to] == done) continue;
            cursor[v] = i;
            path[depth++] = v;
            if (cursor[to]) {
                int first = depth - 1;
                while (path[first] != unsigned(to)) --first;
                CycleDetectionDirectedResult cycle;
                if constexpr (Vertices) cycle.vertices.assign(path + first, path + depth);
                if constexpr (Edges) {
                    cycle.edge_ids.reserve(depth - first);
                    for (int j = first; j < depth; ++j) {
                        int u = path[j];
                        cycle.edge_ids.push_back(read(u, cursor[u]).second);
                    }
                }
                return cycle;
            }
            v = to;
            i = 0;
        }
    }
    return {};
}

template<bool Vertices, bool Edges, class Edge>
CycleDetectionDirectedResult find_cycle(const vector<vector<Edge>>& g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    return find_cycle<Vertices, Edges>(g.size(),
        [&](int v, unsigned i) {
            assert(g[v].size() < ~0u);
            return i < g[v].size() ? i + 1 : 0;
        },
        [&](int v, unsigned i) { return g[v][i - 1]; });
}
}

inline vector<int> cycle_detection_directed_vertices(const vector<vector<int>> &g) {
    if (g.empty()) return {};
    return cycle_detection_directed_detail::find_cycle<true, false>(g).vertices;
}

inline CycleDetectionDirectedResult cycle_detection_directed_with_edges(const vector<vector<pair<int, int>>> &g) {
    if (g.empty()) return {};
    return cycle_detection_directed_detail::find_cycle<true, true>(g);
}

inline vector<int> cycle_detection_directed(const vector<vector<pair<int, int>>> &g) {
    if (g.empty()) return {};
    return cycle_detection_directed_detail::find_cycle<false, true>(g).edge_ids;
}

inline vector<int> cycle_detection_directed(const vector<pair<int, int>>& edges, int n) {
    assert(n >= 0 && edges.size() <= size_t(numeric_limits<int>::max()));
    if (edges.empty()) return {};
#ifndef NDEBUG
    for (auto [u, v] : edges) assert(0 <= u && u < n && 0 <= v && v < n);
#endif
    graph_detail::CSR<graph_detail::CSRKind::directed_edge_ids> g(n, edges);
    return cycle_detection_directed_detail::find_cycle<false, true>(n,
        [&](int v, unsigned i) {
            if (!i) i = g.start[v];
            return i < unsigned(g.start[v + 1]) ? i + 1 : 0;
        },
        [&](int, unsigned i) {
            int id = g.elist[i - 1];
            return make_pair(edges[id].second, id);
        }).edge_ids;
}

#endif

/**
 * @brief 有向閉路検出(Directed Cycle Detection)
 */
