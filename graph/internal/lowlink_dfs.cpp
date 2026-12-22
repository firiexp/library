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

template<class Blocks>
vector<vector<int>> block_ids(int n, int count, const Blocks &blocks) {
    vector<vector<int>> ids(n);
    for (int c = 0; c < count; ++c)
        for (int v : blocks[c]) ids[v].push_back(c);
    return ids;
}

class LowLinkDFS {
protected:
    using Graph = CSR<CSRKind::undirected_edge_ids>;
    using Neighbors = CSR<CSRKind::undirected>;

    static int checked_size(int n) {
        assert(n >= 0);
        return n;
    }

    int n;

    explicit LowLinkDFS(int n = 0) : n(checked_size(n)), ord(n, -1), low(n), par(n, -1) {}

    template<class Adjacency, class Enter, class Finish, class Record = std::nullptr_t>
    void traverse(const Adjacency &g, Enter enter, Finish finish, Record record = nullptr) {
        constexpr bool Direct = is_same_v<Adjacency, Neighbors>;
        fill(ord.begin(), ord.end(), -1);
        fill(par.begin(), par.end(), -1);
        struct Frame {
            int v, skip, next;
        };
        vector<Frame> stack;
        size_t depth = min(size_t(n), edges.size());
        if (depth > 1) stack.reserve(depth - 1);
        int pos = 0;
        for (int root = 0; root < n; ++root) {
            if (ord[root] >= 0) continue;
            ord[root] = low[root] = pos++;
            enter(root, -1);
            Frame cur{root, -1, g.start[root]};
            while (true) {
                int v = cur.v;
                if (cur.next == g.start[v + 1]) {
                    if (stack.empty()) break;
                    cur = stack.back();
                    stack.pop_back();
                    int p = cur.v;
                    low[p] = min(low[p], low[v]);
                    finish(p, v);
                    continue;
                }
                int e = g.elist[cur.next++];
                if (e == cur.skip) {
                    if constexpr (Direct) cur.skip = -1;
                    continue;
                }
                int u = Direct ? e : edges[e].first ^ edges[e].second ^ v;
                if constexpr (!is_same_v<Record, std::nullptr_t>) {
                    if (ord[u] < ord[v]) record(u, v);
                }
                if (ord[u] >= 0) {
                    low[v] = min(low[v], ord[u]);
                    continue;
                }
                par[u] = v;
                ord[u] = low[u] = pos++;
                enter(u, v);
                if (g.start[u + 1] - g.start[u] == 1) {
                    finish(v, u);
                    continue;
                }
                stack.push_back(cur);
                cur = {u, Direct ? v : e, g.start[u]};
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
