#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BRIDGE_TREE_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BRIDGE_TREE_CPP

#include "twoedgeconnectedcomponents.cpp"

struct BridgeTree {
    int n, component_count;
    TwoEdgeConnectedComponents tecc;
    vector<vector<int>> tree;
    graph_detail::BlockList<int> nodes;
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
    bool is_bridge(int u, int v) const { return tecc.is_bridge(u, v); }

    void add_edge(int u, int v) {
        tecc.add_edge(u, v);
    }

    int build() {
        component_count = tecc.build();
        id = std::move(tecc.id);
        nodes = std::move(tecc.out);
        tree.assign(component_count, {});
        edges.clear();
        for (int i = 0; i < (int)tecc.edges.size(); ++i) {
            if (!tecc.is_bridge_edge(i)) continue;
            auto [a, b] = tecc.edges[i];
            int u = id[a], v = id[b];
            tree[u].push_back(v);
            tree[v].push_back(u);
            edges.emplace_back(u, v);
        }
        return component_count;
    }
};

#endif

/**
 * @brief 橋木(Bridge Tree)
 */
