#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BICONNECTED_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_BICONNECTED_COMPONENTS_CPP

#include "../internal/lowlink_dfs.cpp"

class BiconnectedComponents : public graph_detail::LowLinkDFS {
    template<class It>
    void add_vertices(It first, It last, vector<int> &seen) {
        auto [u, v] = *first++;
        int component = bcc_vertices.size();
        bcc_vertices.push_back({u, v});
        if (first == last) return;
        auto &vertices = bcc_vertices.back();
        vertices.reserve(min(n, int(last - first) + 2));
        seen[u] = seen[v] = component;
        for (; first != last; ++first) {
            auto [a, b] = *first;
            if (seen[a] != component) {
                seen[a] = component;
                vertices.push_back(a);
            }
            if (seen[b] != component) {
                seen[b] = component;
                vertices.push_back(b);
            }
        }
    }

public:
    vector<vector<pair<int, int>>> bcc_edges;
    vector<vector<int>> bcc_vertices;
    explicit BiconnectedComponents(int n) : LowLinkDFS(n) {}

    explicit BiconnectedComponents(const vector<vector<int>> &adj) : BiconnectedComponents(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    const vector<int> &component_vertices(int c) const { return bcc_vertices[c]; }

    vector<vector<int>> component_ids() const {
        return graph_detail::block_ids(n, bcc_vertices.size(), bcc_vertices);
    }

    void add_edge(int u, int v) {
        if (u != v) edges.emplace_back(u, v);
    }

    int build(bool build_edges = true) {
        Neighbors G(n, edges);
        bcc_edges.clear();
        bcc_vertices.clear();
        vector<int> seen(build_edges ? 0 : n, -1);
        traverse(G, [](int, int) {}, [&](auto begin, auto end) {
            if (build_edges) bcc_edges.emplace_back(begin, end);
            else add_vertices(begin, end, seen);
        });
        if (build_edges) {
            vector<int> seen(n, -1);
            bcc_vertices.reserve(bcc_edges.size());
            for (const auto &block : bcc_edges) add_vertices(block.begin(), block.end(), seen);
        }
        for (int i = 0; i < n; ++i) {
            if(G.start[i] == G.start[i + 1]){
                if (build_edges) bcc_edges.emplace_back();
                bcc_vertices.push_back({i});
            }
        }
        return bcc_vertices.size();
    }
};

/**
 * @brief 二重連結成分分解(Biconnected Components)
 */

#endif
