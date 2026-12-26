#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_TWOEDGECONNECTEDCOMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_TWOEDGECONNECTEDCOMPONENTS_CPP

#include "../internal/lowlink_dfs.cpp"
#include "../internal/block_list.cpp"

class TwoEdgeConnectedComponents : public graph_detail::LowLinkDFS {
public:
    vector<int> id, size;
    graph_detail::BlockList<int> out;
    explicit TwoEdgeConnectedComponents(int n) : LowLinkDFS(n), size(n, 1) {}

    explicit TwoEdgeConnectedComponents(const vector<vector<int>> &adj) : TwoEdgeConnectedComponents(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    auto component_vertices(int c) const { return out[c]; }
    int component_id(int v) const {
        assert(0 <= v && v < int(id.size()));
        return id[v];
    }

    bool is_bridge_edge(int edge_id) const {
        assert(0 <= edge_id && edge_id < int(edges.size()));
        auto [u, v] = edges[edge_id];
        return is_bridge(u, v);
    }

    int add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        assert(edges.size() < size_t(numeric_limits<int>::max() / 2));
        edges.emplace_back(u, v);
        return (int)edges.size() - 1;
    }

    int build() {
        assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
        int count = 0;
        traverse(Neighbors(n, edges), [&](int v, int p) {
            size[v] = 1;
            count += p < 0;
        }, [&](int p, int v) {
            size[p] += size[v];
            count += low[v] == ord[v];
        });
        out.reset(count, n);
        if (count == 1 || count == n) {
            out.data.resize(n);
            iota(out.data.begin(), out.data.end(), 0);
            if (count == 1) {
                id.assign(n, 0);
                out.finish();
            } else {
                id.resize(n);
                iota(id.begin(), id.end(), 0);
                out.ends.resize(n);
                iota(out.ends.begin(), out.ends.end(), size_t(1));
            }
            return count;
        }
        id.assign(n, -1);
        for (int v = 0; v < n; ++v) {
            if (id[v] < 0) {
                int top = v;
                while (id[top] < 0 && low[top] < ord[top]) top = par[top];
                if (id[top] < 0) {
                    id[top] = int(out.size());
                    out.ends.push_back(0);
                }
                for (int u = v; u != top; u = par[u]) id[u] = id[top];
            }
            ++out.ends[id[v]];
        }
        assert(int(out.size()) == count);
        out.allocate();
        for (int v = 0; v < n; ++v) out.data[out.ends[id[v]]++] = v;
        return count;
    }
};

/**
 * @brief 二辺連結成分分解(Two-Edge-Connected Components)
 */

#endif
