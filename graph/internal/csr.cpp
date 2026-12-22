#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_CSR_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_CSR_CPP

namespace graph_detail {
enum class CSRKind { directed, directed_edge_ids, undirected, undirected_edge_ids };

template<CSRKind Kind>
struct CSR {
    static constexpr bool directed = Kind == CSRKind::directed || Kind == CSRKind::directed_edge_ids;
    std::vector<int> start, elist;

    CSR() = default;

    CSR(int n, const std::vector<std::pair<int, int>> &edges, bool reverse = false)
        : start(std::size_t(n) + 1), elist(edges.size() * (directed ? 1 : 2)) {
        for (auto [u, v] : edges) {
            if constexpr (directed) {
                ++start[reverse ? v : u];
            } else {
                ++start[u];
                ++start[v];
            }
        }
        for (int i = 0; i < n; ++i) start[i + 1] += start[i];
        for (int id = static_cast<int>(edges.size()); id > 0;) {
            auto [u, v] = edges[--id];
            if constexpr (directed) {
                if (reverse) std::swap(u, v);
                elist[--start[u]] = Kind == CSRKind::directed ? v : id;
            } else {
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
