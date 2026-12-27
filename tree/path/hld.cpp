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

    vector<int> component_roots;
    vector<pair<int, int>> pending;
    bool built = false;

    void build_adjacency() {
        if (!G.start.empty() && pending.empty()) return;
        if (G.elist.empty()) {
            graph_detail::CSR<graph_detail::CSRKind::undirected> graph(n, pending);
            G.start.swap(graph.start);
            G.elist.swap(graph.elist);
        } else {
            vector<pair<int, int>> all;
            all.reserve(G.elist.size() + 2 * pending.size());
            for (int v = 0; v < n; ++v) {
                for (int u : G[v]) all.emplace_back(v, u);
            }
            for (auto [u, v] : pending) {
                all.emplace_back(u, v);
                all.emplace_back(v, u);
            }
            G = Adjacency(n, all);
        }
        vector<pair<int, int>>().swap(pending);
    }

    void decompose(int root, int c, int &pos, vector<int> &order) {
        auto &child_begin = id, &child_end = tree_id;
        order.clear();
        order.push_back(root);
        par[root] = -1;
        dep[root] = 0;
        for (int i = 0; i < (int)order.size(); ++i) {
            int v = order[i];
            child_begin[v] = order.size();
            for (int u : G[v]) {
                if (u == par[v]) continue;
                par[u] = v;
                dep[u] = dep[v] + 1;
                order.push_back(u);
            }
        }
        int end = order.size();
        for (int i = end - 1; i >= 0; --i) {
            int v = order[i], sum = 1, best = 0, heavy = -1;
            for (int j = child_begin[v]; j < end; ++j) {
                int size = sub_size[order[j]];
                sum += size;
                if (size > best) {
                    best = size;
                    heavy = j;
                }
            }
            sub_size[v] = sum;
            if (heavy != -1) swap(order[heavy], order[child_begin[v]]);
            child_end[v] = end;
            end = child_begin[v];
        }
        int stack = n;
        id_inv[--stack] = root;
        while (stack < n) {
            int v = id_inv[stack++];
            Chain path{pos, par[v] < 0 ? -1 : id[par[v]]};
            while (true) {
                int l = child_begin[v], r = child_end[v];
                id[v] = pos;
                chain[pos] = path;
                id_inv[pos++] = v;
                tree_id[v] = c;
                if (l == r) break;
                while (--r > l) id_inv[--stack] = order[r];
                v = order[l];
            }
        }
    }

    int ascend(int a, int k) const {
        while (a - k < chain[a].first) {
            k -= a - chain[a].first + 1;
            a = chain[a].up;
        }
        return id_inv[a - k];
    }

public:
    struct Chain {
        int first, up;
    };

    int n;
    Adjacency G;
    vector<Chain> chain;
    vector<int> par, dep, sub_size, id, id_inv, tree_id;

    explicit HeavyLightDecomposition(int n)
        : n(n), chain(n), par(n), dep(n), sub_size(n), id(n), id_inv(n), tree_id(n) {
        assert(n >= 0);
    }

    HeavyLightDecomposition(int n, const vector<pair<int, int>> &edges, int root = 0) : HeavyLightDecomposition(n) {
        for (auto [u, v] : edges) assert(0 <= u && u < n && 0 <= v && v < n);
        pending = edges;
        build(root);
    }

    HeavyLightDecomposition(int n, const vector<pair<int, int>> &edges, vector<int> roots) : HeavyLightDecomposition(n) {
        for (auto [u, v] : edges) assert(0 <= u && u < n && 0 <= v && v < n);
        pending = edges;
        build(std::move(roots));
    }

    explicit HeavyLightDecomposition(const vector<vector<int>> &g, int root = 0) : HeavyLightDecomposition(g.size()) {
        G.start.resize(n + 1);
        G.elist.reserve(2ULL * n);
        for (int v = 0; v < n; ++v) {
            for (int u : g[v]) assert(0 <= u && u < n);
            G.elist.insert(G.elist.end(), g[v].begin(), g[v].end());
            G.start[v + 1] = G.elist.size();
        }
        build(root);
    }

    HeavyLightDecomposition(const vector<vector<int>> &g, vector<int> roots) : HeavyLightDecomposition(g.size()) {
        G.start.resize(n + 1);
        G.elist.reserve(2ULL * n);
        for (int v = 0; v < n; ++v) {
            for (int u : g[v]) assert(0 <= u && u < n);
            G.elist.insert(G.elist.end(), g[v].begin(), g[v].end());
            G.start[v + 1] = G.elist.size();
        }
        build(std::move(roots));
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (pending.empty()) pending.reserve(n - 1);
        pending.emplace_back(u, v);
        built = false;
    }

    void build(int root = 0) {
        if (n == 0) {
            built = true;
            return;
        }
        build(vector<int>{root});
    }

    void build(vector<int> roots) {
        built = true;
        if (n == 0) return;
        build_adjacency();
        int c = 0, pos = 0;
        vector<int> order;
        order.reserve(n);
        component_roots = move(roots);
        for (int root : component_roots) {
            assert(0 <= root && root < n);
            decompose(root, c++, pos, order);
        }
    }

    int head(int v) const {
        assert(built && 0 <= v && v < n);
        return id_inv[chain[id[v]].first];
    }

    int component_root(int v) const {
        assert(built && 0 <= v && v < n);
        return component_roots[tree_id[v]];
    }

    bool is_ancestor(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        return id[u] <= id[v] && id[v] < id[u] + sub_size[u];
    }

    int lca(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        int a = id[u], b = id[v];
        while (true) {
            if (a > b) swap(a, b);
            if (chain[b].first <= a) return id_inv[a];
            b = chain[b].up;
        }
    }

    int parent(int v) const {
        assert(built && 0 <= v && v < n);
        return par[v];
    }

    int edge_index(int v) const {
        assert(built && 0 <= v && v < n);
        return par[v] == -1 ? -1 : id[v];
    }

    int edge_index(int u, int v) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        if (par[u] == v) return id[u];
        if (par[v] == u) return id[v];
        return -1;
    }

    int ancestor(int v, int k) const {
        assert(built && 0 <= v && v < n);
        if (k < 0 || k > dep[v]) return -1;
        return ascend(id[v], k);
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (dep[u] - dep[w]) + (dep[v] - dep[w]);
    }

    int jump(int u, int v, int k) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        if (k < 0 || tree_id[u] != tree_id[v]) return -1;
        int a = id[u], b = id[v], down = 0;
        while (chain[a].first != chain[b].first) {
            if (a > b) {
                int len = a - chain[a].first + 1;
                if (k < len) return id_inv[a - k];
                k -= len;
                a = chain[a].up;
            } else {
                down += b - chain[b].first + 1;
                b = chain[b].up;
            }
        }
        int len = a < b ? b - a : a - b;
        if (k <= len) return id_inv[a < b ? a + k : a - k];
        k -= len;
        return k > down ? -1 : ascend(id[v], down - k);
    }

    pair<int, int> path_intersection(int a, int b, int c, int d) const {
        assert(built && 0 <= a && a < n && 0 <= b && b < n && 0 <= c && c < n && 0 <= d && d < n);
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
        if (x == y) {
            if (!is_ancestor(x, c) && !is_ancestor(x, d)) return {-1, -1};
            if (!is_ancestor(lca(c, d), x)) return {-1, -1};
        }
        auto rank = [&](int v) { return is_ancestor(v, a) ? -dep[v] : dep[v]; };
        if (rank(x) > rank(y)) swap(x, y);
        return {x, y};
    }

    pair<int, int> subtree(int v, bool edge = false) const {
        assert(built && 0 <= v && v < n);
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
        if (!is_ancestor(v, root)) {
            auto [l, r] = subtree(v, edge);
            if (l < r) f(l, r);
            return;
        }
        auto [begin, end] = subtree(component_root(v), edge);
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
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        int a = id[u], b = id[v];
        while (true) {
            if (a > b) swap(a, b);
            if (chain[b].first <= a) break;
            f(chain[b].first, b + 1);
            b = chain[b].up;
        }
        if (a + edge <= b) f(a + edge, b + 1);
    }

    template<typename F>
    void path_ordered(int u, int v, const F &f, bool edge = false) const {
        assert(built && 0 <= u && u < n && 0 <= v && v < n);
        struct Interval { int l, r; };
        Interval pending[numeric_limits<unsigned>::digits];
        int size = 0;
        int a = id[u], b = id[v];
        while (chain[a].first != chain[b].first) {
            if (a > b) {
                f(chain[a].first, a + 1, true);
                a = chain[a].up;
            } else {
                pending[size++] = {chain[b].first, b + 1};
                b = chain[b].up;
            }
        }
        if (a <= b) {
            if (a + edge <= b) f(a + edge, b + 1, false);
        } else {
            f(b + edge, a + 1, true);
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
