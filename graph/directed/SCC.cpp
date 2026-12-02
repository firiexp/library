#ifndef FIRIEXP_LIBRARY_GRAPH_SCC_CPP
#define FIRIEXP_LIBRARY_GRAPH_SCC_CPP

namespace scc_detail {
struct CSR {
    vector<int> start, elist;

    CSR() = default;
    CSR(int n, const vector<pair<int, int>> &edges, bool reverse = false)
        : start(n + 1), elist(edges.size()) {
        for (auto [u, v] : edges) ++start[reverse ? v : u];
        for (int i = 1; i <= n; ++i) start[i] += start[i - 1];
        for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
            auto [u, v] = *it;
            if (reverse) swap(u, v);
            elist[--start[u]] = v;
        }
    }
};

inline int decompose(const CSR &g, vector<int> &vs, vector<int> &used, vector<int> &cmp) {
    int n = int(g.start.size()) - 1;
    struct Frame {
        int v, next, low;
    };
    vector<Frame> dfs;
    vector<int> active;
    int max_depth = min<size_t>(n, g.elist.size() + 1);
    dfs.reserve(max_depth);
    active.reserve(max_depth);
    vs.clear();
    vs.reserve(n);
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
            vs.push_back(v);
            if (dfs.empty()) break;
            int child_low = low;
            frame = dfs.back();
            dfs.pop_back();
            frame.low = min(frame.low, child_low);
        }
    }
    for (int &c : cmp) c = count - 1 - c;
    fill(used.begin(), used.end(), 1);
    return count;
}
}

class SCC {
    int n = 0;
    vector<pair<int, int>> edges;

public:
    vector<vector<int>> G_out;
    vector<int> vs, used, cmp, sz;
    SCC() = default;
    explicit SCC(int n) : n(n), used(n), cmp(n), sz(n) {}

    void add_edge(int a, int b){
        edges.emplace_back(a, b);
    }

    int build(bool build_dag = true) {
        scc_detail::CSR g(n, edges);
        int k = scc_detail::decompose(g, vs, used, cmp);
        sz.assign(k, 0);
        for (int c : cmp) ++sz[c];
        G_out.assign(build_dag ? k : 0, {});
        if (!build_dag || k <= 1) return k;
        auto &start = g.start;
        fill(start.begin(), start.begin() + k + 1, 0);
        for (auto [u, v] : edges) {
            if (cmp[u] != cmp[v]) ++start[cmp[v]];
        }
        for (int i = 1; i <= k; ++i) start[i] += start[i - 1];
        for (auto [u, v] : edges) {
            int from = cmp[u], to = cmp[v];
            if (from != to) g.elist[--start[to]] = from;
        }
        vector<int> seen(k, -1);
        for (int to = 0; to < k; ++to) {
            for (int i = start[to]; i < start[to + 1]; ++i) {
                int from = g.elist[i];
                if (seen[from] == to) continue;
                seen[from] = to;
                G_out[from].push_back(to);
            }
        }
        return k;
    }

    int operator[](int k) const { return cmp[k]; }

    vector<vector<int>> groups() const {
        vector<vector<int>> result(sz.size());
        for (int c = 0; c < int(sz.size()); ++c) result[c].reserve(sz[c]);
        for (int v = 0; v < n; ++v) result[cmp[v]].push_back(v);
        return result;
    }
};

#endif

/**
 * @brief 強連結成分分解(SCC)
 */
