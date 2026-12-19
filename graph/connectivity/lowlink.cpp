#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_LOWLINK_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_LOWLINK_CPP

#include "../internal/lowlink_dfs.cpp"

class LowLink : public graph_detail::LowLinkDFS {
    void sort_bridges(Graph &G) {
        int b = (int)bridge.size();
        if (b <= 1) return;
        int lg = 32 - __builtin_clz((unsigned)(b - 1));
        if (1LL * b * lg <= n) {
            sort(bridge.begin(), bridge.end());
            return;
        }
        fill(G.start.begin(), G.start.end(), 0);
        for (auto [u, v] : bridge) ++G.start[v + 1];
        for (int i = 0; i < n; ++i) G.start[i + 1] += G.start[i];
        for (auto [u, v] : bridge) {
            int p = G.start[v]++;
            G.elist[2 * p] = u;
            G.elist[2 * p + 1] = v;
        }
        fill(G.start.begin(), G.start.end(), 0);
        for (int i = 0; i < b; ++i) ++G.start[G.elist[2 * i] + 1];
        for (int i = 0; i < n; ++i) G.start[i + 1] += G.start[i];
        for (int i = 0; i < b; ++i) {
            int u = G.elist[2 * i], v = G.elist[2 * i + 1];
            bridge[G.start[u]++] = {u, v};
        }
    }
public:
    vector<int> articulation;
    vector<pair<int, int>> bridge;
    vector<char> cut;
    LowLink() = default;
    explicit LowLink(int n) : LowLinkDFS(n), cut(n) {}

    explicit LowLink(const vector<vector<int>> &adj) : LowLink(int(adj.size())) {
        graph_detail::build_undirected(*this, adj);
    }

    void add_edge(int u, int v) {
        if (u != v) edges.emplace_back(u, v);
    }

    bool is_cut_vertex(int v) const { return cut[v]; }

    void build() {
        Graph G(n, edges);
        fill(cut.begin(), cut.end(), 0);
        articulation.clear();
        bridge.clear();
        int children = 0;
        traverse(G, [&](int, int p) {
            if (p < 0) children = 0;
            else if (par[p] < 0 && ++children > 1) cut[p] = 1;
        }, [&](int p, int v) {
            if (par[p] >= 0 && ord[p] <= low[v]) cut[p] = 1;
            if (ord[p] < low[v]) bridge.emplace_back(min(p, v), max(p, v));
        });
        for (int i = 0; i < n; ++i)
            if (cut[i]) articulation.push_back(i);
        sort_bridges(G);
    }
};

#endif

/**
 * @brief LowLink
 */
