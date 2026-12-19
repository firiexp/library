#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_FUNCTIONAL_GRAPH_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_FUNCTIONAL_GRAPH_CPP

struct FunctionalGraph {
    static constexpr int LOG = 63;

    int n;
    vector<int> to;
    vector<vector<int>> up;
    vector<int> comp_id;
    vector<int> cycle_pos;
    vector<int> cycle_len;
    vector<int> dist_to_cycle;
    vector<int> cycle_entry;
    vector<vector<int>> cycles;

    explicit FunctionalGraph(int n)
        : n(n),
          to(n, -1),
          comp_id(n, -1),
          cycle_pos(n, -1),
          cycle_len(n, 0),
          dist_to_cycle(n, -1),
          cycle_entry(n, -1) {}

    explicit FunctionalGraph(const vector<int> &to)
        : FunctionalGraph((int)to.size()) {
        this->to = to;
        build();
    }

    void set_edge(int v, int nxt) {
        to[v] = nxt;
    }

    void build() {
        vector<int> indeg(n);
        for (int v = 0; v < n; ++v) ++indeg[to[v]];

        vector<int> que, order;
        que.reserve(n);
        order.reserve(n);
        for (int v = 0; v < n; ++v) {
            if (indeg[v] == 0) que.push_back(v);
        }
        for (int head = 0; head < (int)que.size(); ++head) {
            int v = que[head];
            order.push_back(v);
            int nxt = to[v];
            if (--indeg[nxt] == 0) que.push_back(nxt);
        }

        comp_id.assign(n, -1);
        cycle_pos.assign(n, -1);
        cycle_len.assign(n, 0);
        dist_to_cycle.assign(n, -1);
        cycle_entry.assign(n, -1);
        cycles.clear();

        vector<int> seen(n);
        for (int v = 0; v < n; ++v) {
            if (indeg[v] == 0 || seen[v]) continue;
            int cid = cycles.size();
            vector<int> cyc;
            int cur = v;
            do {
                seen[cur] = 1;
                comp_id[cur] = cid;
                cycle_pos[cur] = cyc.size();
                dist_to_cycle[cur] = 0;
                cycle_entry[cur] = cur;
                cyc.push_back(cur);
                cur = to[cur];
            } while (cur != v);
            for (int x : cyc) cycle_len[x] = cyc.size();
            cycles.push_back(cyc);
        }

        int max_depth = 0;
        for (int i = (int)order.size() - 1; i >= 0; --i) {
            int v = order[i];
            int nxt = to[v];
            comp_id[v] = comp_id[nxt];
            cycle_pos[v] = cycle_pos[nxt];
            cycle_len[v] = cycle_len[nxt];
            dist_to_cycle[v] = dist_to_cycle[nxt] + 1;
            if (max_depth < dist_to_cycle[v]) max_depth = dist_to_cycle[v];
            cycle_entry[v] = cycle_entry[nxt];
        }

        int levels = 1;
        while ((1LL << levels) <= max_depth) ++levels;
        up.assign(levels, vector<int>(n, -1));
        up[0] = to;
        for (int k = 0; k + 1 < levels; ++k) {
            for (int v = 0; v < n; ++v) {
                up[k + 1][v] = up[k][up[k][v]];
            }
        }
    }

    int jump(int v, long long k) const {
        if (k >= dist_to_cycle[v]) {
            const auto &cyc = cycles[comp_id[v]];
            long long offset = (k - dist_to_cycle[v]) % cycle_len[v];
            return cyc[(cycle_pos[v] + offset) % cycle_len[v]];
        }
        for (int i = 0; k; ++i, k >>= 1) {
            if (k & 1) v = up[i][v];
        }
        return v;
    }

    int distance(int s, int t) const {
        if (comp_id[s] != comp_id[t]) return -1;
        if (dist_to_cycle[t] == 0) {
            int offset = cycle_pos[t] - cycle_pos[s];
            if (offset < 0) offset += cycle_len[s];
            return dist_to_cycle[s] + offset;
        }
        int d = dist_to_cycle[s] - dist_to_cycle[t];
        return d >= 0 && jump(s, d) == t ? d : -1;
    }

    int meeting_time(int u, int v) const {
        if (u == v) return 0;
        if (comp_id[u] != comp_id[v]) return -1;
        auto phase = [&](int x) {
            int pos = (cycle_pos[x] - dist_to_cycle[x]) % cycle_len[x];
            return pos < 0 ? pos + cycle_len[x] : pos;
        };
        if (phase(u) != phase(v)) return -1;
        if (dist_to_cycle[u] != dist_to_cycle[v]) {
            return dist_to_cycle[u] > dist_to_cycle[v] ? dist_to_cycle[u] : dist_to_cycle[v];
        }
        int steps = 0;
        for (int k = (int)up.size() - 1; k >= 0; --k) {
            if (up[k][u] == up[k][v]) continue;
            u = up[k][u];
            v = up[k][v];
            steps += 1 << k;
        }
        return steps + 1;
    }

    bool in_cycle(int v) const {
        return dist_to_cycle[v] == 0;
    }

    int cycle_id(int v) const {
        return comp_id[v];
    }

    int cycle_size(int v) const {
        return cycle_len[v];
    }

    int steps_to_cycle(int v) const {
        return dist_to_cycle[v];
    }

    int cycle_vertex(int v) const {
        return cycle_entry[v];
    }

    int cycle_index(int v) const {
        return cycle_pos[v];
    }

    const vector<int> &cycle(int id) const {
        return cycles[id];
    }
};

#endif

/**
 * @brief Functional Graph
 */
