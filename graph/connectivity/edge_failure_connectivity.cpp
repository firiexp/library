#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_EDGE_FAILURE_CONNECTIVITY_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_EDGE_FAILURE_CONNECTIVITY_CPP

#include "../internal/lowlink_dfs.cpp"

class EdgeFailureConnectivity : private graph_detail::LowLinkDFS {
    vector<int> child, component, subtree;
    bool built = false, single_component = false;

    static int vertex_count(size_t size) {
        assert(size <= size_t(numeric_limits<int>::max()));
        return int(size);
    }

    bool in_subtree(int root, int v) const {
        return unsigned(ord[v]) - unsigned(ord[root]) < unsigned(subtree[root]);
    }

public:
    explicit EdgeFailureConnectivity(int n) : LowLinkDFS(n), component(n), subtree(n) {}

    explicit EdgeFailureConnectivity(const vector<vector<int>> &adj) : EdgeFailureConnectivity(vertex_count(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    bool is_bridge(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        return LowLinkDFS::is_bridge(u, v);
    }

    int add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        built = false;
        assert(edges.size() < size_t(numeric_limits<int>::max()) / 2);
        edges.emplace_back(u, v);
        return int(edges.size()) - 1;
    }

    void build() {
        assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
        bool has_bridge = false;
        traverse(Neighbors(n, edges), [&](int v, int p) {
            component[v] = p < 0 ? v : component[p];
            subtree[v] = 1;
        }, [&](int p, int v) {
            subtree[p] += subtree[v];
            has_bridge |= ord[p] < low[v];
        });
        single_component = n == 0 || subtree[component[0]] == n;
        child.clear();
        if (has_bridge) {
            child.reserve(edges.size());
            for (auto [u, v] : edges) {
                if (ord[u] > ord[v]) swap(u, v);
                child.push_back(ord[u] < low[v] ? v : -1);
            }
        }
        built = true;
    }

    bool connected_without_edge(int u, int v, int edge_id) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        assert(0 <= edge_id && edge_id < int(edges.size()));
        if (!single_component && component[u] != component[v]) return false;
        if (child.empty()) return true;
        int c = child[edge_id];
        return c < 0 || in_subtree(c, u) == in_subtree(c, v);
    }

    int component_size_without_edge(int u, int edge_id) const {
        assert(built && 0 <= u && u < n);
        assert(0 <= edge_id && edge_id < int(edges.size()));
        int total = single_component ? n : subtree[component[u]];
        if (child.empty()) return total;
        int c = child[edge_id];
        if (c < 0 || (!single_component && component[c] != component[u])) return total;
        return in_subtree(c, u) ? subtree[c] : total - subtree[c];
    }
};

#endif

/**
 * @brief 辺除去後の連結判定
 */
