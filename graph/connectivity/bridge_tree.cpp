#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BRIDGE_TREE_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BRIDGE_TREE_CPP

#include "twoedgeconnectedcomponents.cpp"

struct BridgeTree {
    int n, component_count;
    TwoEdgeConnectedComponents tecc;
    graph_detail::BlockList<int> tree, nodes;
    vector<pair<int, int>> edges;
    vector<int> id;

    explicit BridgeTree(int n) : n(n), component_count(0), tecc(n), id(n, -1) {}

    explicit BridgeTree(const vector<vector<int>> &adj) : BridgeTree(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    auto component_vertices(int c) const { return nodes[c]; }
    int component_id(int v) const {
        assert(0 <= v && v < n);
        return id[v];
    }
    bool is_bridge(int u, int v) const {
        assert(0 <= u && u < n && 0 <= v && v < n);
        return tecc.is_bridge(u, v);
    }

    void add_edge(int u, int v) {
        tecc.add_edge(u, v);
    }

    int build() {
        tecc.id.swap(id);
        std::swap(tecc.out, nodes);
        component_count = tecc.build();
        id = std::move(tecc.id);
        nodes = std::move(tecc.out);
        edges.clear();
        tree.ends.assign(component_count, 0);
        tree.data.clear();
        if (component_count <= 1 || tecc.edges.empty()) return component_count;
        edges.reserve(min(size_t(component_count - 1), tecc.edges.size()));
        for (int v = 0; v < n; ++v) {
            int p = tecc.par[v];
            if (p < 0 || tecc.ord[v] != tecc.low[v]) continue;
            int a = id[p], b = id[v];
            edges.emplace_back(a, b);
            ++tree.ends[a];
            ++tree.ends[b];
        }
        tree.allocate();
        for (auto [a, b] : edges) {
            tree.data[tree.ends[a]++] = b;
            tree.data[tree.ends[b]++] = a;
        }
        return component_count;
    }
};

#endif

/**
 * @brief 橋木(Bridge Tree)
 */
