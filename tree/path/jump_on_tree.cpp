#ifndef FIRIEXP_LIBRARY_TREE_PATH_JUMP_ON_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_JUMP_ON_TREE_CPP

class JumpOnTree {
    inline static constexpr int step_limit = 64;
    struct Step { int a[4]; };
    vector<Step> steps;
    int height = 0;
    bool built = false;
    vector<int> degree, neighbor_xor;
    vector<int> up, vertex;
    struct Path { int start, depth, parent; };
    vector<Path> paths;

    void build_chains(const vector<int>& order) {
        paths.assign(n, {-1, 1, -1});
        for (int i = n - 1; i > 0; --i) {
            int v = order[i];
            auto &p = paths[up[v]];
            p.depth += paths[v].depth;
            int &heavy = p.parent;
            if (heavy < 0 || paths[heavy].depth < paths[v].depth) heavy = v;
        }
        vertex.clear();
        vertex.reserve(n);
        for (int v : order) {
            if (paths[v].start >= 0) continue;
            Path path{int(vertex.size()), depth[v], up[v]};
            for (int u = v; u != -1; ) {
                int next = paths[u].parent;
                paths[u] = path;
                vertex.push_back(u);
                u = next;
            }
        }
    }

public:
    int n;
    vector<int> depth;

    explicit JumpOnTree(int n) : degree(n), neighbor_xor(n), n(n), depth(n, -1) {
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
        int pos = n, leaves = 0;
        for (int i = 0; i < n; ++i) {
            leaves += degree[i] == 1;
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
        assert(pos == 1);
        order[0] = root;
        up[root] = -1;
        depth[root] = 0;
        height = 0;
        for (int i = 1; i < n; ++i) {
            int v = order[i];
            depth[v] = depth[up[v]] + 1;
            height = max(height, depth[v]);
        }
        if (height > step_limit || (height > 32 && leaves <= n / 8)) {
            vector<Step>().swap(steps);
            build_chains(order);
        } else {
            vector<Path>().swap(paths);
            vector<int>().swap(vertex);
            if (height <= 8) {
                vector<Step>().swap(steps);
                return;
            }
            steps.resize(n);
            up[root] = root;
            for (int v = 0; v < n; ++v) {
                int p = up[v], a = up[p], b = up[a];
                steps[v] = {{p, a, b, up[b]}};
            }
        }
    }

    int ancestor(int v, int k) const {
        assert(built && 0 <= v && v < n);
        if (k < 0 || k > depth[v]) return -1;
        if (!paths.empty()) {
            int target = depth[v] - k;
            auto path = paths[v];
            while (path.depth > target) path = paths[path.parent];
            return vertex[path.start + (target - path.depth)];
        }
        if (!k) return v;
        if (height <= 8) {
            for (; k; --k) v = up[v];
            return v;
        }
        while (k > 4) v = steps[v].a[3], k -= 4;
        return steps[v].a[k - 1];
    }

    int lca(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        if (height <= 1) return u == v || depth[u] == 0 ? u : up[u];
        if (!paths.empty()) {
            while (paths[u].start != paths[v].start) {
                if (paths[u].depth > paths[v].depth) u = paths[u].parent;
                else v = paths[v].parent;
            }
            return depth[u] < depth[v] ? u : v;
        }
        if (depth[u] < depth[v]) swap(u, v);
        u = ancestor(u, depth[u] - depth[v]);
        if (height <= 8) {
            while (u != v) u = up[u], v = up[v];
            return u;
        }
        if (u == v) return u;
        while (steps[u].a[3] != steps[v].a[3]) u = steps[u].a[3], v = steps[v].a[3];
        const auto &a = steps[u].a, &b = steps[v].a;
        if (a[1] == b[1]) return a[0] == b[0] ? a[0] : a[1];
        return a[2] == b[2] ? a[2] : a[3];
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (depth[u] - depth[w]) + (depth[v] - depth[w]);
    }

    int jump(int s, int t, int k) const {
        assert(built && 0 <= s && s < n && 0 <= t && t < n);
        if (s == t) return k == 0 ? s : -1;
        if (!k) return s;
        if (k < 0 || k - depth[s] > depth[t]) return -1;
        if (!depth[s]) return ancestor(t, depth[t] - k);
        if (k == 1 && depth[s] >= depth[t]) return up[s];
        if (k <= depth[s] - depth[t]) return ancestor(s, k);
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
