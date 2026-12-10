class JumpOnTree {
    static constexpr int doubling_depth_limit = 64;
    int logn;
    vector<int> up, head, index, vertex;

    void build_depth(int root) {
        up.assign(n, -1);
        fill(depth.begin(), depth.end(), -1);
        vector<int> offset(n + 1);
        for (int v = 0; v < n; ++v) offset[v + 1] = offset[v] + (int)G[v].size();
        vector<int> to(offset[n]);
        for (int v = 0; v < n; ++v) {
            int ptr = offset[v];
            for (int u : G[v]) to[ptr++] = u;
        }
        vector<int> st;
        st.reserve(n);
        st.push_back(root);
        depth[root] = 0;
        while (!st.empty()) {
            int v = st.back();
            st.pop_back();
            int pv = up[v];
            for (int i = offset[v]; i < offset[v + 1]; ++i) {
                int u = to[i];
                if (u == pv) continue;
                up[u] = v;
                depth[u] = depth[v] + 1;
                st.push_back(u);
            }
        }
    }

    void build_chains(int root) {
        vector<int> order;
        order.reserve(n);
        order.push_back(root);
        for (int i = 0; i < (int)order.size(); ++i) {
            int v = order[i];
            for (int u : G[v]) {
                if (u == up[v]) continue;
                order.push_back(u);
            }
        }
        vector<int> heavy(n, -1);
        index.assign(n, 1);
        for (int i = (int)order.size() - 1; i >= 0; --i) {
            int v = order[i];
            int p = up[v];
            if (p == -1) continue;
            index[p] += index[v];
            if (heavy[p] == -1 || index[v] > index[heavy[p]]) heavy[p] = v;
        }
        head.resize(n);
        vertex.clear();
        vertex.reserve(n);
        for (int v : order) {
            if (up[v] != -1 && heavy[up[v]] == v) continue;
            for (int u = v; u != -1; u = heavy[u]) {
                head[u] = v;
                index[u] = vertex.size();
                vertex.push_back(u);
            }
        }
    }

public:
    int n;
    vector<vector<int>> G;
    vector<int> depth;

    explicit JumpOnTree(int n) : logn(0), n(n), G(n), depth(n, -1) {}

    void add_edge(int u, int v) {
        G[u].emplace_back(v);
        G[v].emplace_back(u);
    }

    void build(int root = 0) {
        if (n == 0) return;
        build_depth(root);
        int max_depth = *max_element(depth.begin(), depth.end());
        if (max_depth > doubling_depth_limit) {
            logn = 0;
            build_chains(root);
            return;
        }
        logn = 1;
        while ((1LL << logn) <= max_depth) ++logn;
        up.resize((size_t)logn * n, -1);
        for (int k = 0; k + 1 < logn; ++k) {
            const int *cur = up.data() + k * n;
            int *nxt = up.data() + (k + 1) * n;
            for (int v = 0; v < n; ++v) {
                int p = cur[v];
                nxt[v] = (p == -1 ? -1 : cur[p]);
            }
        }
    }

    int ancestor(int v, int k) const {
        if (k < 0 || k > depth[v]) return -1;
        if (logn == 0) {
            int target = depth[v] - k;
            while (depth[head[v]] > target) v = up[head[v]];
            return vertex[index[v] - (depth[v] - target)];
        }
        const int *row = up.data();
        while (k) {
            if (k & 1) v = row[v];
            row += n;
            k >>= 1;
        }
        return v;
    }

    int lca(int u, int v) const {
        if (logn <= 1) {
            if (logn == 1) return u == v || depth[u] == 0 ? u : up[u];
            while (head[u] != head[v]) {
                if (depth[head[u]] < depth[head[v]]) swap(u, v);
                u = up[head[u]];
            }
            return depth[u] < depth[v] ? u : v;
        }
        if (depth[u] < depth[v]) swap(u, v);
        u = ancestor(u, depth[u] - depth[v]);
        if (u == v) return u;
        for (int k = logn - 1; k >= 0; --k) {
            const int *row = up.data() + k * n;
            if (row[u] == row[v]) continue;
            u = row[u];
            v = row[v];
        }
        return up[u];
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return depth[u] + depth[v] - 2 * depth[w];
    }

    int jump(int s, int t, int k) const {
        if (k < 0) return -1;
        int w = lca(s, t);
        int a = depth[s] - depth[w];
        int b = depth[t] - depth[w];
        if (k > a + b) return -1;
        if (k <= a) return ancestor(s, k);
        return ancestor(t, a + b - k);
    }
};

/**
 * @brief Jump on Tree
 */
