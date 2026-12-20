#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_CSR_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_CSR_CPP

namespace graph_detail {
enum class CSRKind { directed, undirected, undirected_edge_ids };

template<CSRKind Kind>
struct CSR {
    std::vector<int> start, elist;

    CSR() = default;

    CSR(int n, const std::vector<std::pair<int, int>> &edges, bool reverse = false)
        : start(n + 1), elist(edges.size() * (Kind == CSRKind::directed ? 1 : 2)) {
        for (auto [u, v] : edges) {
            if constexpr (Kind == CSRKind::directed) {
                ++start[reverse ? v : u];
            } else {
                ++start[u];
                ++start[v];
            }
        }
        for (int i = 1; i <= n; ++i) start[i] += start[i - 1];
        if constexpr (Kind == CSRKind::directed) {
            for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
                auto [u, v] = *it;
                if (reverse) std::swap(u, v);
                elist[--start[u]] = v;
            }
        } else {
            for (int id = static_cast<int>(edges.size()); id > 0;) {
                auto [u, v] = edges[--id];
                elist[--start[v]] = Kind == CSRKind::undirected ? u : id;
                elist[--start[u]] = Kind == CSRKind::undirected ? v : id;
            }
        }
    }
};
}

#endif

/**
 * @brief CSR 隣接表の構築
 */
