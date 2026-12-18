#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_LOWLINK_DFS_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_LOWLINK_DFS_CPP

#include "csr.cpp"

namespace graph_detail {
template<class Graph>
void build_undirected(Graph &graph, const vector<vector<int>> &adj) {
    for (int u = 0; u < int(adj.size()); ++u) {
        bool loop = false;
        for (int v : adj[u]) {
            if (u == v) loop = !loop;
            if (u < v || (u == v && loop)) graph.add_edge(u, v);
        }
    }
    graph.build();
}

inline vector<vector<int>> block_ids(int n, int count, const vector<vector<int>> &blocks) {
    vector<vector<int>> ids(n);
    for (int c = 0; c < count; ++c)
        for (int v : blocks[c]) ids[v].push_back(c);
    return ids;
}

class LowLinkDFS {
protected:
    using Graph = CSR<CSRKind::undirected_edge_ids>;
    struct Neighbors {
        vector<int> start, elist;

        Neighbors(int n, const vector<pair<int, int>> &edges) : start(n + 1), elist(edges.size() * 2) {
            for (auto &&[u, v] : edges) {
                ++start[u + 1];
                ++start[v + 1];
            }
            for (int i = 0; i < n; ++i) start[i + 1] += start[i];
            auto counter = start;
            for (auto [u, v] : edges) {
                elist[counter[u]++] = v;
                elist[counter[v]++] = u;
            }
        }
    };

    int n;

    explicit LowLinkDFS(int n = 0) : n(n), ord(n, -1), low(n), par(n, -1) {}

    template<class Adjacency, class Enter, class Finish>
    void traverse(const Adjacency &g, Enter enter, Finish finish) {
        constexpr bool Blocks = is_same_v<Adjacency, Neighbors>;
        fill(ord.begin(), ord.end(), -1);
        fill(par.begin(), par.end(), -1);
        struct Frame {
            int v, skip, next, first;
        };
        vector<Frame> stack;
        if constexpr (!Blocks) stack.reserve(n);
        vector<pair<int, int>> pending;
        int pos = 0;
        for (int root = 0; root < n; ++root) {
            if (ord[root] >= 0) continue;
            ord[root] = low[root] = pos++;
            enter(root, -1);
            Frame cur{root, -1, g.start[root], 0};
            while (true) {
                int v = cur.v;
                if (cur.next == g.start[v + 1]) {
                    if (stack.empty()) break;
                    int first = cur.first;
                    cur = stack.back();
                    stack.pop_back();
                    int p = cur.v;
                    low[p] = min(low[p], low[v]);
                    if constexpr (Blocks) {
                        if (ord[p] <= low[v]) {
                            finish(pending.rbegin(), pending.rend() - first);
                            pending.resize(first);
                        }
                    } else finish(p, v);
                    continue;
                }
                int e = g.elist[cur.next++];
                if (e == cur.skip) {
                    if constexpr (Blocks) cur.skip = -1;
                    continue;
                }
                int u = Blocks ? e : edges[e].first ^ edges[e].second ^ v;
                if constexpr (Blocks) {
                    if (ord[u] < ord[v]) pending.push_back(minmax(u, v));
                }
                if (ord[u] >= 0) {
                    low[v] = min(low[v], ord[u]);
                    continue;
                }
                par[u] = v;
                ord[u] = low[u] = pos++;
                enter(u, v);
                if (g.start[u + 1] - g.start[u] == 1) {
                    if constexpr (Blocks) {
                        finish(pending.rbegin(), pending.rbegin() + 1);
                        pending.pop_back();
                    } else finish(v, u);
                    continue;
                }
                stack.push_back(cur);
                cur = {u, Blocks ? v : e, g.start[u], Blocks ? int(pending.size()) - 1 : 0};
            }
        }
    }

public:
    vector<int> ord, low, par;
    vector<pair<int, int>> edges;

    bool is_bridge(int u, int v) const {
        if (ord[u] > ord[v]) swap(u, v);
        return ord[u] < low[v];
    }
};
}

#endif

/**
 * @brief 無向グラフの LowLink 探索
 */
