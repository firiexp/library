#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_FUNCTIONAL_GRAPH_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_FUNCTIONAL_GRAPH_CPP

class FunctionalGraph {
    struct Node {
        int component, pos, phase, depth;
    };
    vector<Node> nodes;
    vector<vector<int>> short_up, long_up;
    vector<int> nearest, chain_start, ladder;
    unsigned residue = 0;
    static constexpr int short_levels = 4;
    int shift = short_levels + 1;

    static int checked_size(int n) {
        assert(n >= 0);
        return n;
    }

    static int checked_size(size_t n) {
        assert(n <= size_t(numeric_limits<int>::max()));
        return int(n);
    }

    const Node &info(int v) const {
        assert(0 <= v && v < n);
        return nodes[v];
    }

    void build_jumps(const vector<int> &peeled, int depth) {
        short_up.clear();
        long_up.clear();
        chain_start.clear();
        ladder.clear();
        int bits = 1;
        for (int x = n; x > 1; x /= 2) ++bits;
        while ((1 << shift) < bits) ++shift;
        int block = 1 << shift;
        for (int k = 2; k <= (1 << short_levels) && k < depth; k *= 2) {
            auto &row = short_up.emplace_back(n);
            const auto &prev = k == 2 ? to : short_up[short_up.size() - 2];
            for (int v = 0; v < n; ++v) row[v] = prev[prev[v]];
        }
        if (depth <= block) return;

        vector<int> count(block);
        for (int v : peeled) ++count[nodes[v].depth & (block - 1)];
        int rem = min_element(count.begin(), count.end()) - count.begin();
        residue = rem;
        int width = count[rem];
        chain_start.reserve(width);
        ladder.reserve(size_t(width) * block);
        auto &parent = long_up.emplace_back();
        parent.reserve(width);
        for (int i = (int)peeled.size() - 1; i >= 0; --i) {
            int v = peeled[i], above = nearest[to[v]];
            if ((nodes[v].depth & (block - 1)) == rem) {
                int id = ladder.size();
                nearest[v] = id;
                chain_start.push_back(id && above == id - 1 ? chain_start.back() : id);
                ladder.push_back(v);
                parent.push_back(above);
            } else {
                nearest[v] = above;
            }
        }
        for (int i = 1; i < block; ++i) {
            size_t base = size_t(i - 1) * width;
            for (int j = 0; j < width; ++j) ladder.push_back(to[ladder[base + j]]);
        }
        for (int steps = unsigned(depth) >> shift; steps >= 2; steps /= 2) {
            auto &row = long_up.emplace_back(width);
            const auto &prev = long_up[long_up.size() - 2];
            for (int i = 0; i < width; ++i)
                row[i] = prev[i] < 0 ? -1 : prev[prev[i]];
        }
    }

    int ancestor(int v, int k) const {
        if (k >= (1 << shift)) {
            unsigned mask = (1u << shift) - 1;
            unsigned offset = k - ((nodes[v].depth - residue) & mask);
            int j = nearest[v];
            int steps = offset >> shift;
            if (j - steps >= chain_start[j]) {
                j -= steps;
            } else {
                for (int i = 0; steps; ++i, steps /= 2)
                    if (steps & 1) j = long_up[i][j];
            }
            return ladder[(offset & mask) * chain_start.size() + j];
        }
        while (k >= (1 << short_levels)) {
            v = short_up[short_levels - 1][v];
            k -= 1 << short_levels;
        }
        if (k & 1) v = to[v];
        for (int i = 0; k >= 2; ++i) {
            k /= 2;
            if (k & 1) v = short_up[i][v];
        }
        return v;
    }

public:
    int n;
    vector<int> to;
    vector<vector<int>> cycles;

    explicit FunctionalGraph(int n) : nodes(checked_size(n)), n(n), to(n, -1) {}

    explicit FunctionalGraph(const vector<int> &to)
        : nodes(checked_size(to.size())), n(int(to.size())), to(to) {
        build();
    }

    void set_edge(int v, int nxt) {
        assert(0 <= v && v < n && 0 <= nxt && nxt < n);
        to[v] = nxt;
    }

    void build() {
        auto &remaining = nearest;
        remaining.assign(n, 0);
        for (int u : to) {
            assert(0 <= u && u < n);
            ++remaining[u];
        }
        vector<int> peeled;
        peeled.reserve(n);
        for (int i = 0; i < n; ++i) {
            int v = i;
            while (remaining[v] == 0) {
                remaining[v] = -1;
                peeled.push_back(v);
                v = to[v];
                --remaining[v];
            }
        }

        cycles.clear();
        for (int v = 0; v < n; ++v) {
            if (remaining[v] <= 0) continue;
            int id = cycles.size();
            auto &cyc = cycles.emplace_back();
            int u = v;
            do {
                int pos = cyc.size();
                nodes[u] = {id, pos, pos, 0};
                remaining[u] = -1;
                cyc.push_back(u);
                u = to[u];
            } while (u != v);
        }
        int depth = 0;
        for (int i = (int)peeled.size() - 1; i >= 0; --i) {
            int v = peeled[i];
            Node x = nodes[to[v]];
            if (!x.phase) x.phase = cycles[x.component].size();
            --x.phase;
            ++x.depth;
            nodes[v] = x;
            depth = max(depth, x.depth);
        }

        build_jumps(peeled, depth);
    }

    int jump(int v, long long k) const {
        assert(0 <= v && v < n && k >= 0);
        if (!k) return v;
        const auto &x = nodes[v];
        if (k < x.depth) return ancestor(v, (int)k);
        const auto &cyc = cycles[x.component];
        int len = cyc.size();
        int offset = k % len;
        if (offset >= len - x.phase) offset -= len;
        return cyc[x.phase + offset];
    }

    int distance(int s, int t) const {
        assert(0 <= s && s < n && 0 <= t && t < n);
        const auto &a = nodes[s], &b = nodes[t];
        if (a.component != b.component) return -1;
        if (b.depth) {
            if (a.pos != b.pos || a.depth <= b.depth) return s == t ? 0 : -1;
            int d = a.depth - b.depth;
            return ancestor(s, d) == t ? d : -1;
        }
        int offset = b.pos - a.pos;
        if (offset < 0) offset += cycle_size(s);
        return a.depth + offset;
    }

    int meeting_time(int u, int v) const {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return 0;
        const auto &a = nodes[u], &b = nodes[v];
        if (a.component != b.component || a.phase != b.phase) return -1;
        if (a.depth != b.depth) return max(a.depth, b.depth);
        if (a.depth > (1 << shift) && nearest[u] != nearest[v]) {
            int x = nearest[u], y = nearest[v];
            for (int i = (int)long_up.size() - 1; i >= 0; --i) {
                if (long_up[i][x] == long_up[i][y]) continue;
                x = long_up[i][x];
                y = long_up[i][y];
            }
            u = ladder[x];
            v = ladder[y];
        }
        for (int i = (int)short_up.size() - 1; i >= 0; --i) {
            while (short_up[i][u] != short_up[i][v]) {
                u = short_up[i][u];
                v = short_up[i][v];
            }
        }
        return a.depth - nodes[u].depth + (to[u] == to[v] ? 1 : 2);
    }

    bool in_cycle(int v) const { return steps_to_cycle(v) == 0; }
    int cycle_id(int v) const { return info(v).component; }
    int cycle_size(int v) const { return cycles[cycle_id(v)].size(); }
    int steps_to_cycle(int v) const { return info(v).depth; }
    int cycle_vertex(int v) const { return cycles[cycle_id(v)][cycle_index(v)]; }
    int cycle_index(int v) const { return info(v).pos; }

    const vector<int> &cycle(int id) const {
        assert(0 <= id && id < (int)cycles.size());
        return cycles[id];
    }
};

#endif

/**
 * @brief Functional Graph
 */
