#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_DECOMPOSITION_QUERY_HELPER_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_DECOMPOSITION_QUERY_HELPER_CPP

using namespace std;

struct CentroidDecompositionQueryHelper {
    class Rows {
        friend struct CentroidDecompositionQueryHelper;
        vector<size_t> offset;
        vector<int> values;

    public:
        struct Row {
            vector<int>::const_iterator first, last;
            auto begin() const { return first; }
            auto end() const { return last; }
            size_t size() const { return last - first; }
            bool empty() const { return first == last; }
            int operator[](size_t i) const { return first[i]; }
            int front() const { return *first; }
            int back() const { return last[-1]; }
        };

        Rows() = default;
        explicit Rows(size_t n) : offset(n + 1) {}

        size_t size() const { return offset.empty() ? 0 : offset.size() - 1; }

        Row operator[](size_t v) const {
            return {values.begin() + offset[v], values.begin() + offset[v + 1]};
        }

        bool operator==(const Rows &other) const {
            return offset == other.offset && values == other.values;
        }
    };

    int n, root;
    vector<vector<int>> G, tree;
    Rows path, dist;
    vector<int> sz, parent, depth;
    vector<char> used;

    explicit CentroidDecompositionQueryHelper(int n)
        : n(n), root(-1), G(n), tree(n), path(n), dist(n), sz(n), parent(n, -1), depth(n), used(n, 0) {}

    void add_edge(int u, int v) {
        G[u].push_back(v);
        G[v].push_back(u);
    }

    int build(int start = 0) {
        return build_from(G, start);
    }

    int build_from(const vector<vector<int>> &graph, int start = 0) {
        tree.assign(n, {});
        fill(parent.begin(), parent.end(), -1);
        fill(depth.begin(), depth.end(), 0);
        fill(used.begin(), used.end(), 0);
        dfs_parent.resize(n);
        order.reserve(n);
        path.offset.resize(size_t(n) + 1);
        if (n == 0) {
            dist.offset = path.offset;
            return root = -1;
        }
        int total = dfs_size(graph, start);
        vector<pair<int, int>> edges;
        edges.reserve(total - 1);
        for (int i = 1; i < total; ++i) {
            int v = order[i];
            edges.emplace_back(dfs_parent[v], v);
        }
        root = decompose(graph, start, -1, 0, total);
        for (int v = 0; v < n; ++v)
            path.offset[v + 1] = path.offset[v] + (used[v] ? depth[v] + 1 : 0);
        dist.offset = path.offset;
        path.values.resize(path.offset.back());
        dist.values.assign(path.offset.back(), n - 1);
        for (int v = 0; v < n; ++v) {
            if (!used[v]) continue;
            size_t i = path.offset[v];
            dist.values[i] = 0;
            for (int c = v; c != -1; c = parent[c]) path.values[i++] = c;
        }
        for (auto it = edges.rbegin(); it != edges.rend(); ++it) relax(it->second, it->first);
        for (auto [p, v] : edges) relax(p, v);
        return root;
    }

private:
    vector<int> dfs_parent, order;

    int dfs_size(const vector<vector<int>> &graph, int v) {
        order.clear();
        order.push_back(v);
        dfs_parent[v] = -1;
        for (int i = 0; i < (int)order.size(); ++i) {
            int x = order[i];
            sz[x] = 1;
            for (int u : graph[x]) {
                if (u == dfs_parent[x] || used[u]) continue;
                dfs_parent[u] = x;
                order.push_back(u);
            }
        }
        for (int i = (int)order.size() - 1; i > 0; --i)
            sz[dfs_parent[order[i]]] += sz[order[i]];
        return sz[v];
    }

    int find_centroid(const vector<vector<int>> &graph, int v, int p, int half) {
        while (true) {
            int next = -1;
            for (int u : graph[v]) {
                if (u != p && !used[u] && sz[u] > half) {
                    next = u;
                    break;
                }
            }
            if (next == -1) return v;
            p = v;
            v = next;
        }
    }

    void relax(int from, int to) {
        int count = min(depth[from], depth[to]) + 1;
        const int *src = dist.values.data() + dist.offset[from + 1] - count;
        int *dst = dist.values.data() + dist.offset[to + 1] - count;
        for (int i = 0; i < count; ++i) dst[i] = min(dst[i], src[i] + 1);
    }

    int decompose(const vector<vector<int>> &graph, int start, int p, int dep, int total) {
        int centroid = find_centroid(graph, start, -1, total / 2);
        used[centroid] = 1;
        parent[centroid] = p;
        depth[centroid] = dep;
        for (int u : graph[centroid]) {
            if (used[u]) continue;
            int child = decompose(graph, u, centroid, dep + 1, dfs_size(graph, u));
            tree[centroid].push_back(child);
        }
        return centroid;
    }
};

/**
 * @brief 重心分解クエリ補助(Centroid Query Helper)
 */

#endif
