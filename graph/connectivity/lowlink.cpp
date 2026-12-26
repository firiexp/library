#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_LOWLINK_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_LOWLINK_CPP

#include "../internal/lowlink_dfs.cpp"

class LowLink : public graph_detail::LowLinkDFS {
    void collect(vector<int> &end) {
        for (int v = 0; v < n; ++v) {
            if (cut[v]) articulation.push_back(v);
            end[v] = 0;
            if (par[v] >= 0 && low[v] == ord[v]) ++end[min(par[v], v)];
        }
        end[n] = 0;
        for (int v = 0; v < n; ++v) end[v + 1] += end[v];
        bridge.resize(end[n]);
        if (bridge.empty()) return;
        for (int v = n - 1; v >= 0; --v) {
            int p = par[v];
            if (p < 0 || low[v] != ord[v]) continue;
            if (p < v) {
                bridge[--end[p]] = {p, v};
                continue;
            }
            int i = --end[v];
            while (i + 1 < end[v + 1] && bridge[i + 1].second < p) {
                bridge[i] = bridge[i + 1];
                ++i;
            }
            bridge[i] = {v, p};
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
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u != v) edges.emplace_back(u, v);
    }

    bool is_cut_vertex(int v) const {
        assert(0 <= v && v < n);
        return cut[v];
    }

    void build() {
        assert(edges.size() <= size_t(numeric_limits<int>::max() / 2));
        fill(cut.begin(), cut.end(), 0);
        articulation.clear();
        if (edges.empty()) {
            bridge.clear();
            for (int i = 0; i < n; ++i) {
                ord[i] = low[i] = i;
                par[i] = -1;
            }
            return;
        }
        Neighbors g(n, edges);
        int root_with_child = -1;
        traverse(g, [](int, int) {}, [&](int p, int v) {
            if (low[v] < ord[p]) return;
            if (par[p] >= 0 || p == root_with_child) cut[p] = 1;
            else root_with_child = p;
        });
        collect(g.start);
    }
};

#endif

/**
 * @brief LowLink
 */
