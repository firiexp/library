#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_TWOEDGECONNECTEDCOMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_TWOEDGECONNECTEDCOMPONENTS_CPP

#include "../internal/lowlink_dfs.cpp"

class TwoEdgeConnectedComponents : public graph_detail::LowLinkDFS {
public:
    vector<int> id, size;
    vector<vector<int>> out;
    explicit TwoEdgeConnectedComponents(int n) : LowLinkDFS(n), size(n, 1) {}

    explicit TwoEdgeConnectedComponents(const vector<vector<int>> &adj) : TwoEdgeConnectedComponents(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    const vector<int> &component_vertices(int c) const { return out[c]; }
    int component_id(int v) const { return id[v]; }

    bool is_bridge_edge(int edge_id) const {
        auto [u, v] = edges[edge_id];
        return is_bridge(u, v);
    }

    int add_edge(int u, int v) {
        edges.emplace_back(u, v);
        return (int)edges.size() - 1;
    }

    int build() {
        Graph G(n, edges);
        fill(size.begin(), size.end(), 1);
        out.clear();
        vector<int> order;
        order.reserve(n);
        traverse(G, [&](int v, int) {
            order.push_back(v);
        }, [&](int p, int v) {
            size[p] += size[v];
        });
        id.resize(n);
        for (int v : order) {
            if (par[v] < 0 || ord[par[v]] < low[v]) {
                id[v] = out.size();
                out.emplace_back();
            } else {
                id[v] = id[par[v]];
            }
            out[id[v]].push_back(v);
        }
        return out.size();
    }
};

/**
 * @brief 二辺連結成分分解(Two-Edge-Connected Components)
 */

#endif
