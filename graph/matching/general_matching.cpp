#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_MATCHING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_MATCHING_CPP

class GeneralMatching {
    int n;
    vector<pair<int, int>> edges;
    vector<int> start, elist;
    vector<int> match, parent, base, q;
    vector<bool> used, blossom;

    void build_graph() {
        start.assign(n + 1, 0);
        elist.assign(edges.size() * 2, 0);
        for (auto &&[u, v] : edges) {
            ++start[u + 1];
            ++start[v + 1];
        }
        for (int i = 0; i < n; ++i) start[i + 1] += start[i];
        auto counter = start;
        for (auto &&[u, v] : edges) {
            elist[counter[u]++] = v;
            elist[counter[v]++] = u;
        }
    }

    int lca(int a, int b) {
        vector<bool> seen(n, false);
        while (true) {
            a = base[a];
            seen[a] = true;
            if (match[a] == -1) break;
            a = parent[match[a]];
        }
        while (true) {
            b = base[b];
            if (seen[b]) return b;
            if (match[b] == -1) break;
            b = parent[match[b]];
        }
        return -1;
    }

    void mark_path(int v, int b, int child) {
        while (base[v] != b) {
            blossom[base[v]] = blossom[base[match[v]]] = true;
            parent[v] = child;
            child = match[v];
            v = parent[match[v]];
        }
    }

    int find_path(int root) {
        fill(used.begin(), used.end(), false);
        fill(parent.begin(), parent.end(), -1);
        for (int i = 0; i < n; ++i) base[i] = i;
        int head = 0, tail = 0;
        q[tail++] = root;
        used[root] = true;
        while (head < tail) {
            int v = q[head++];
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (base[v] == base[to] || match[v] == to) continue;
                if (to == root || (match[to] != -1 && parent[match[to]] != -1)) {
                    int cur = lca(v, to);
                    fill(blossom.begin(), blossom.end(), false);
                    mark_path(v, cur, to);
                    mark_path(to, cur, v);
                    for (int i = 0; i < n; ++i) {
                        if (!blossom[base[i]]) continue;
                        base[i] = cur;
                        if (used[i]) continue;
                        used[i] = true;
                        q[tail++] = i;
                    }
                } else if (parent[to] == -1) {
                    parent[to] = v;
                    if (match[to] == -1) return to;
                    int u = match[to];
                    used[u] = true;
                    q[tail++] = u;
                }
            }
        }
        return -1;
    }

public:
    explicit GeneralMatching(int n)
        : n(n), match(n, -1), parent(n), base(n), q(n), used(n), blossom(n) {}

    void add_edge(int u, int v) {
        edges.emplace_back(u, v);
    }

    int max_matching() {
        build_graph();
        int res = 0;
        for (int v = 0; v < n; ++v) {
            if (match[v] != -1) continue;
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (match[to] != -1) continue;
                match[v] = to;
                match[to] = v;
                ++res;
                break;
            }
        }
        for (int i = 0; i < n; ++i) {
            if (match[i] != -1) continue;
            int v = find_path(i);
            if (v == -1) continue;
            ++res;
            while (v != -1) {
                int pv = parent[v];
                int nv = pv == -1 ? -1 : match[pv];
                match[v] = pv;
                if (pv != -1) match[pv] = v;
                v = nv;
            }
        }
        return res;
    }

    const vector<int>& get_match() const {
        return match;
    }

    vector<pair<int, int>> get_pairs() const {
        vector<pair<int, int>> res;
        for (int i = 0; i < n; ++i) {
            if (match[i] == -1 || i > match[i]) continue;
            res.emplace_back(i, match[i]);
        }
        return res;
    }
};

#endif

/**
 * @brief 一般グラフ最大マッチング(General Matching)
 */
