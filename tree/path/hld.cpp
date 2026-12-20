#ifndef FIRIEXP_LIBRARY_TREE_PATH_HLD_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_HLD_CPP

#include "../../graph/internal/csr.cpp"

class HeavyLightDecomposition {
    struct Adjacency : graph_detail::CSR<graph_detail::CSRKind::directed> {
        using CSR::CSR;
        struct Row {
            vector<int>::const_iterator first, last;
            auto begin() const { return first; }
            auto end() const { return last; }
        };
        Row operator[](int v) const {
            return {elist.begin() + start[v], elist.begin() + start[v + 1]};
        }
    };

    vector<pair<int, int>> pending;

    void build_adjacency() {
        if (!G.start.empty() && pending.empty()) return;
        if (!G.elist.empty()) {
            vector<pair<int, int>> all;
            all.reserve(G.elist.size() + pending.size());
            for (int v = 0; v < n; ++v) {
                for (int u : G[v]) all.emplace_back(v, u);
            }
            all.insert(all.end(), pending.begin(), pending.end());
            pending.swap(all);
        }
        G = Adjacency(n, pending);
        vector<pair<int, int>>().swap(pending);
    }

    void dfs_sz(int root, vector<int> &order) {
        order.clear();
        order.push_back(root);
        par[root] = -1;
        dep[root] = 0;
        for (int i = 0; i < (int)order.size(); ++i) {
            int v = order[i];
            for (int u : G[v]) {
                if (u == par[v]) continue;
                par[u] = v;
                dep[u] = dep[v] + 1;
                order.push_back(u);
            }
        }
        for (int i = (int)order.size() - 1; i >= 0; --i) {
            int v = order[i], sum = 1, best = 0, heavy = -1;
            for (int j = G.start[v]; j < G.start[v + 1]; ++j) {
                int u = G.elist[j];
                if (u == par[v]) continue;
                sum += sub_size[u];
                if (sub_size[u] > best) {
                    best = sub_size[u];
                    heavy = j;
                }
            }
            sub_size[v] = sum;
            if (heavy != -1) swap(G.elist[heavy], G.elist[G.start[v]]);
        }
    }

    void dfs_hld(int root, int c, int &pos, vector<int> &stack) {
        stack.clear();
        stack.push_back(root);
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            id[v] = pos;
            id_inv[pos++] = v;
            tree_id[v] = c;
            for (int i = G.start[v + 1] - 1; i >= G.start[v]; --i) {
                int u = G.elist[i];
                if (u == par[v]) continue;
                head[u] = i == G.start[v] ? head[v] : u;
                stack.push_back(u);
            }
        }
    }

public:
    int n;
    Adjacency G;
    vector<int> par, dep, sub_size, id, id_inv, tree_id, head;

    explicit HeavyLightDecomposition(int n)
        : n(n), par(n), dep(n), sub_size(n), id(n), id_inv(n), tree_id(n), head(n) {}

    HeavyLightDecomposition(int n, const vector<pair<int, int>> &edges) : HeavyLightDecomposition(n) {
        for (auto [u, v] : edges) add_edge(u, v);
    }

    explicit HeavyLightDecomposition(const vector<vector<int>> &g) : HeavyLightDecomposition(g.size()) {
        G.start.resize(n + 1);
        G.elist.reserve(2ULL * n);
        for (int v = 0; v < n; ++v) {
            G.elist.insert(G.elist.end(), g[v].begin(), g[v].end());
            G.start[v + 1] = G.elist.size();
        }
    }

    void add_edge(int u, int v) {
        if (pending.empty()) pending.reserve(2ULL * (n - 1));
        pending.emplace_back(u, v);
        pending.emplace_back(v, u);
    }

    void build(vector<int> roots = {0}) {
        if (n == 0) return;
        build_adjacency();
        int c = 0, pos = 0;
        vector<int> order;
        order.reserve(n);
        for (int root : roots) {
            dfs_sz(root, order);
            head[root] = root;
            dfs_hld(root, c++, pos, order);
        }
    }

    int lca(int u, int v) const {
        while(true){
            if(id[u] > id[v]) swap(u, v);
            if(head[u] == head[v]) return u;
            v = par[head[v]];
        }
    }

    int parent(int v) const {
        return par[v];
    }

    int edge_index(int v) const { return par[v] == -1 ? -1 : id[v]; }

    int edge_index(int u, int v) const {
        if (par[u] == v) return id[u];
        if (par[v] == u) return id[v];
        return -1;
    }

    int ancestor(int v, int k) const {
        if (k < 0 || k > dep[v]) return -1;
        while(true) {
            int u = head[v];
            if(id[v] - k >= id[u]) return id_inv[id[v] - k];
            k -= id[v]-id[u]+1;
            v = par[u];
        }
    }

    int distance(int u, int v) const { return dep[u] + dep[v] - 2*dep[lca(u, v)]; }

    int jump(int u, int v, int k) const {
        if (k < 0 || tree_id[u] != tree_id[v]) return -1;
        int w = lca(u, v);
        int up = dep[u] - dep[w];
        int length = up + (dep[v] - dep[w]);
        if (k > length) return -1;
        return k <= up ? ancestor(u, k) : ancestor(v, length - k);
    }

    pair<int, int> path_intersection(int a, int b, int c, int d) const {
        if (tree_id[a] != tree_id[b] || tree_id[a] != tree_id[c] ||
            tree_id[a] != tree_id[d]) return {-1, -1};
        int ab = lca(a, b);
        auto project = [&](int v) {
            int x = lca(a, v), y = lca(b, v), answer = ab;
            if (dep[x] > dep[answer]) answer = x;
            if (dep[y] > dep[answer]) answer = y;
            return answer;
        };
        int x = project(c), y = project(d);
        if (x == y && distance(c, x) + distance(x, d) != distance(c, d)) return {-1, -1};
        if (distance(a, x) > distance(a, y)) swap(x, y);
        return {x, y};
    }

    pair<int, int> subtree(int v, bool edge = false) const {
        return {id[v] + edge, id[v] + sub_size[v]};
    }

    int rerooted_lca(int u, int v, int root) const {
        int answer = lca(u, v);
        int a = lca(u, root), b = lca(v, root);
        if (dep[a] > dep[answer]) answer = a;
        if (dep[b] > dep[answer]) answer = b;
        return answer;
    }

    template<typename F>
    void rerooted_subtree(int v, int root, const F& f, bool edge = false) const {
        auto [l, r] = subtree(v);
        if (id[root] < l || r <= id[root]) {
            if (l + edge < r) f(l + edge, r);
            return;
        }
        auto [begin, end] = subtree(ancestor(v, dep[v]), edge);
        if (v == root) {
            if (begin < end) f(begin, end);
            return;
        }
        int child = ancestor(root, dep[root] - dep[v] - 1);
        auto [cl, cr] = subtree(child);
        if (begin < cl) f(begin, cl);
        if (cr < end) f(cr, end);
    }

    template<typename F>
    void path(int u, int v, const F &f, bool edge = false) const {
        while (head[u] != head[v]){
            if(id[u] > id[v]) swap(u, v);
            f(id[head[v]], id[v]+1);
            v = par[head[v]];
        }
        if(id[u] > id[v]) swap(u, v);
        if (id[u] + edge <= id[v]) f(id[u] + edge, id[v] + 1);
    }

    template<typename F>
    void path_ordered(int u, int v, const F &f, bool edge = false) const {
        struct Interval { int l, r; };
        Interval pending[numeric_limits<unsigned>::digits];
        int size = 0;
        while (head[u] != head[v]) {
            if (id[u] > id[v]) {
                f(id[head[u]], id[u] + 1, true);
                u = par[head[u]];
            } else {
                pending[size++] = {id[head[v]], id[v] + 1};
                v = par[head[v]];
            }
        }
        if (id[u] <= id[v]) {
            if (id[u] + edge <= id[v]) f(id[u] + edge, id[v] + 1, false);
        } else {
            f(id[v] + edge, id[u] + 1, true);
        }
        while (size) {
            auto [l, r] = pending[--size];
            f(l, r, false);
        }
    }

    template<typename F>
    void apply_subtree(int v, const F &f, bool edge = false) const {
        auto [l, r] = subtree(v, edge);
        f(l, r);
    }

    template<typename T, typename Q, typename F>
    T path_query(int u, int v, const T &e, const Q &q, const F &f, bool edge = false) const {
        T result = e;
        path(u, v, [&](int l, int r) { result = f(result, q(l, r)); }, edge);
        return result;
    }

    template<typename T, typename QL, typename QR, typename F>
    T path_query_ordered(int u, int v, const T &e, const QL &ql, const QR &qr, const F &f, bool edge = false) const {
        T result = e;
        path_ordered(u, v, [&](int l, int r, bool reversed) {
            result = f(result, reversed ? qr(l, r) : ql(l, r));
        }, edge);
        return result;
    }

    template<typename Q>
    decltype(auto) subtree_query(int v, const Q &q, bool edge = false) const {
        auto [l, r] = subtree(v, edge);
        return q(l, r);
    }
};

/**
 * @brief HL分解(HL Decomposition)
 */

#endif
