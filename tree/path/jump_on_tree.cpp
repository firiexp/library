#ifndef FIRIEXP_LIBRARY_TREE_PATH_JUMP_ON_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_JUMP_ON_TREE_CPP

class JumpOnTree {
    static constexpr int doubling_depth_limit = 64;
    int logn;
    bool built = false;
    vector<int> degree, neighbor_xor;
    vector<int> up, head, index, vertex;

    void build_chains(const vector<int>& order) {
        vector<int> heavy(n, -1);
        index.assign(n, 1);
        for (int i = n - 1; i > 0; --i) {
            int v = order[i];
            int p = up[v];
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
    vector<int> depth;

    explicit JumpOnTree(int n) : logn(0), degree(n), neighbor_xor(n), n(n), depth(n, -1) {
        assert(n >= 0);
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        ++degree[u];
        ++degree[v];
        neighbor_xor[u] ^= v;
        neighbor_xor[v] ^= u;
        built = false;
    }

    void build(int root = 0) {
        built = true;
        if (n == 0) return;
        assert(0 <= root && root < n);
        up = neighbor_xor;
        auto& remaining = depth;
        remaining = degree;
        vector<int> order(n);
        int pos = n;
        for (int i = 0; i < n; ++i) {
            int v = i;
            while (v != root && remaining[v] == 1) {
                order[--pos] = v;
                int p = up[v];
                remaining[v] = 0;
                --remaining[p];
                up[p] ^= v;
                v = p;
            }
        }
        order[0] = root;
        up[root] = -1;
        depth[root] = 0;
        int max_depth = 0;
        for (int i = 1; i < n; ++i) {
            int v = order[i];
            depth[v] = depth[up[v]] + 1;
            max_depth = max(max_depth, depth[v]);
        }
        if (max_depth > doubling_depth_limit) {
            logn = 0;
            build_chains(order);
            return;
        }
        logn = 1;
        while ((1LL << logn) <= max_depth) ++logn;
        up.resize((size_t)logn * n, -1);
        for (int k = 0; k + 1 < logn; ++k) {
            int *nxt = up.data() + (size_t)(k + 1) * n;
            const int *cur = nxt - n;
            for (int v = 0; v < n; ++v) {
                int p = cur[v];
                nxt[v] = (p == -1 ? -1 : cur[p]);
            }
        }
    }

    int ancestor(int v, int k) const {
        assert(built && 0 <= v && v < n);
        if (k < 0 || k > depth[v]) return -1;
        if (logn == 0) {
            int target = depth[v] - k;
            while (depth[head[v]] > target) v = up[head[v]];
            return vertex[index[v] - (depth[v] - target)];
        }
        while (k) {
            v = up[(size_t)__builtin_ctz(k) * n + v];
            k &= k - 1;
        }
        return v;
    }

    int lca(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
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
            const int *row = up.data() + (size_t)k * n;
            if (row[u] == row[v]) continue;
            u = row[u];
            v = row[v];
        }
        return up[u];
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (depth[u] - depth[w]) + (depth[v] - depth[w]);
    }

    int jump(int s, int t, int k) const {
        assert(built && 0 <= s && s < n && 0 <= t && t < n);
        if (s == t) return k == 0 ? s : -1;
        if (k < 0 || k >= n) return -1;
        if (k <= depth[s] - depth[t]) return ancestor(s, k);
        if (k - depth[s] > depth[t]) return -1;
        int w = lca(s, t);
        int a = depth[s] - depth[w];
        int b = depth[t] - depth[w];
        if (k > a + b) return -1;
        if (k <= a) return ancestor(s, k);
        return ancestor(t, a + b - k);
    }
};

#endif

/**
 * @brief Jump on Tree
 */
