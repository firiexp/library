#ifndef FIRIEXP_LIBRARY_GRAPH_INTERNAL_SCC_DECOMPOSE_CPP
#define FIRIEXP_LIBRARY_GRAPH_INTERNAL_SCC_DECOMPOSE_CPP

namespace scc_detail {
template<class Graph>
inline int decompose(const Graph &g, vector<int> &active, vector<int> &used, vector<int> &cmp) {
    int n = int(g.start.size() - 1);
    struct Frame {
        int v;
        typename decltype(g.start)::value_type next;
        int low;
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
}

#endif

/**
 * @brief CSR 隣接表の強連結成分分解
 */
