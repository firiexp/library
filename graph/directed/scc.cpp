#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_SCC_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_SCC_CPP

#include "../internal/csr.cpp"
#include "../internal/block_list.cpp"

namespace scc_detail {
using CSR = graph_detail::CSR<graph_detail::CSRKind::directed>;

inline int decompose(const CSR &g, vector<int> &active, vector<int> &used, vector<int> &cmp) {
    int n = int(g.start.size() - 1);
    struct Frame {
        int v, next, low;
    };
    vector<Frame> dfs;
    int max_depth = min<size_t>(n, g.elist.size() + 1);
    dfs.reserve(max_depth);
    active.clear();
    active.reserve(max_depth);
    used.assign(n, -1);
    cmp.resize(n);
    int order = 0, count = 0;
    auto enter = [&](int v) {
        used[v] = order++;
        active.push_back(v);
        return Frame{v, g.start[v], used[v]};
    };
    for (int root = 0; root < n; ++root) {
        if (used[root] != -1) continue;
        Frame frame = enter(root);
        while (true) {
            auto &[v, next, low] = frame;
            if (next < g.start[v + 1]) {
                int u = g.elist[next++];
                if (used[u] == -1) {
                    dfs.push_back(frame);
                    frame = enter(u);
                } else {
                    low = min(low, used[u]);
                }
                continue;
            }
            if (low == used[v]) {
                int u;
                do {
                    u = active.back();
                    active.pop_back();
                    used[u] = n;
                    cmp[u] = count;
                } while (u != v);
                ++count;
            }
            if (dfs.empty()) break;
            int child_low = low;
            frame = dfs.back();
            dfs.pop_back();
            frame.low = min(frame.low, child_low);
        }
    }
    for (int &c : cmp) c = count - 1 - c;
    return count;
}

inline void build_dag(CSR &g, const vector<pair<int, int>> &edges, const vector<int> &cmp,
                      int k, vector<int> &seen, graph_detail::BlockList<int> &G_out) {
    if (k <= 1) {
        G_out = {};
        G_out.ends.resize(k);
        return;
    }
    G_out.ends.assign(k, 0);
    auto &start = g.start;
    fill(start.begin(), start.begin() + k + 1, 0);
    for (auto [u, v] : edges) {
        if (cmp[u] != cmp[v]) ++start[cmp[v]];
    }
    for (int i = 0; i < k; ++i) start[i + 1] += start[i];
    for (auto [u, v] : edges) {
        int from = cmp[u], to = cmp[v];
        if (from != to) g.elist[--start[to]] = from;
    }
    int m = 0;
    for (int to = 0; to < k; ++to) {
        int first = start[to];
        start[to] = m;
        for (int i = first; i < start[to + 1]; ++i) {
            int from = g.elist[i];
            if (seen[from] == to) continue;
            seen[from] = to;
            ++G_out.ends[from];
            g.elist[m++] = from;
        }
    }
    start[k] = m;
    G_out.allocate();
    for (int to = 0; to < k; ++to) {
        for (int i = start[to]; i < start[to + 1]; ++i) {
            int from = g.elist[i];
            G_out.data[G_out.ends[from]++] = to;
        }
    }
}

inline int condense(int n, const vector<pair<int, int>> &edges, vector<int> &cmp,
                    graph_detail::BlockList<int> &G_out) {
    CSR g(n, edges);
    vector<int> active, seen;
    int k = decompose(g, active, seen, cmp);
    build_dag(g, edges, cmp, k, seen, G_out);
    return k;
}
}

class SCC {
    int n = 0;
    vector<pair<int, int>> edges;
    bool built = false;

public:
    graph_detail::BlockList<int> G_out;
    vector<int> cmp, sz;
    SCC() = default;
    explicit SCC(int n, int capacity = 0) : n(n) {
        assert(n >= 0 && capacity >= 0);
        edges.reserve(capacity);
    }

    void add_edge(int a, int b) {
        assert(0 <= a && a < n && 0 <= b && b < n);
        assert(edges.size() < size_t(numeric_limits<int>::max()));
        edges.emplace_back(a, b);
        built = false;
    }

    int build(bool build_dag = true) {
        int k;
        if (build_dag) {
            k = scc_detail::condense(n, edges, cmp, G_out);
        } else {
            G_out = {};
            vector<int> active, seen;
            k = scc_detail::decompose(scc_detail::CSR(n, edges), active, seen, cmp);
        }
        sz.assign(k, 0);
        for (int c : cmp) ++sz[c];
        built = true;
        return k;
    }

    int operator[](int v) const {
        assert(built && 0 <= v && v < (int)cmp.size());
        return cmp[v];
    }

    graph_detail::BlockList<int> groups() const {
        assert(built && (int)cmp.size() == n);
        graph_detail::BlockList<int> result;
        result.ends.assign(sz.begin(), sz.end());
        result.allocate();
        for (int v = 0; v < n; ++v) result.data[result.ends[cmp[v]]++] = v;
        return result;
    }
};

#endif

/**
 * @brief 強連結成分分解(SCC)
 */
