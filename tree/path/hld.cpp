#ifndef FIRIEXP_LIBRARY_TREE_PATH_HLD_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_HLD_CPP

class HeavyLightDecomposition {
public:
    struct Chain { int first, up; };

private:
    struct Adjacency {
        vector<unsigned> data;
        size_t offset = 0;
        struct Row {
            vector<unsigned>::const_iterator first, last;
            auto begin() const { return first; }
            auto end() const { return last; }
        };
        Row operator[](int v) const {
            auto p = data.begin() + offset;
            return {p + data[v], p + data[v + 1]};
        }
    };

    vector<int> component_roots;
    int queued = 0;
    unsigned distance_limit = 0;
    bool built = false;

    bool valid(int v) const { return built && 0 <= v && v < n; }

    template<class Edge>
    void append(const vector<Edge> &edges, size_t count) {
        size_t off = size_t(n) + 1;
        vector<unsigned> s(off + (G.data.size() - G.offset) + 2 * count);
        if (G.offset) for (int v = 0; v < n; ++v) s[v] = G.data[v + 1] - G.data[v];
        for (size_t i = 0; i < count; ++i) {
            auto [u, v] = edges[i];
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            ++s[u];
            ++s[v];
        }
        for (int i = 0; i < n; ++i) s[i + 1] += s[i];
        auto *p = s.data() + off;
        for (size_t i = count; i; ) {
            auto [u, v] = edges[--i];
            p[--s[u]] = v;
            p[--s[v]] = u;
        }
        if (G.offset) for (int v = 0; v < n; ++v) {
            for (unsigned j = G.data[v + 1]; j > G.data[v]; ) p[--s[v]] = G.data[off + --j];
        }
        G.data.swap(s);
        G.offset = off;
    }

    void decompose(int root, int c, int &pos) {
        auto *order = chain.data() + pos;
        order[0] = {root, -1};
        int end = 1, last = 1, depth = 0;
        for (int i = 0; i < end; ++i) {
            auto [v, parent] = order[i];
            if (i == last) {
                ++depth;
                last = end;
            }
            dep[v] = depth;
            par[v] = parent;
            order[i].up = end;
            for (int u : G[v]) {
                if (u == parent) continue;
                assert(end < n - pos);
                order[end++] = {u, v};
            }
        }
        distance_limit = max(distance_limit, min(unsigned(n - 1), 2u * depth));
        if (end == depth + 1) {
            for (int i = 0; i < end; ++i) {
                int v = order[i].first;
                order[i].up = i ? -2 : -1;
                id[v] = pos;
                id_inv[pos++] = v;
                sub_size[v] = end - i;
                if (c) tree_id[v] = c;
            }
            return;
        }
        for (int i = end - 1; i >= 0; --i) {
            auto [v, l] = order[i];
            int sum = 1, best = 0, heavy = -1;
            for (int j = l; j < end; ++j) {
                int size = order[j].up;
                sum += size;
                if (size > best) {
                    best = size;
                    heavy = j;
                }
            }
            sub_size[v] = order[i].up = sum;
            if (heavy != -1) {
                swap(order[heavy], order[l]);
                order[l].first = ~order[l].first;
            }
            id[v] = l == end ? -1 : end - 1;
            end = l;
        }
        int stack = n;
        id_inv[--stack] = root;
        while (stack < n) {
            int v = id_inv[stack++];
            int up = par[v] < 0 ? -1 : id[par[v]];
            while (true) {
                int i = id[v];
                id[v] = pos;
                chain[pos].up = up;
                up = -2;
                id_inv[pos++] = v;
                if (c) tree_id[v] = c;
                if (i < 0) break;
                while (order[i].first >= 0) id_inv[--stack] = order[i--].first;
                v = ~order[i].first;
            }
        }
    }

    int project(int a, int b, int ab, int v) const {
        assert(valid(v) && tree_id[ab] == tree_id[v]);
        if (!is_ancestor(ab, v)) return ab;
        int x = lca(a, v);
        return x == ab ? lca(b, v) : x;
    }

    int ascend(int a, int k) const {
        while (a - k < chain[a].first) {
            k -= a - chain[a].first + 1;
            a = chain[a].up;
        }
        return id_inv[a - k];
    }

public:
    int n;
    Adjacency G;
    vector<Chain> chain;
    vector<int> par, dep, sub_size, id, id_inv, tree_id;

    explicit HeavyLightDecomposition(int n)
        : n(n), chain(n), par(n), dep(n), sub_size(n), id(n), id_inv(n), tree_id(n) {
        assert(n >= 0);
    }

    HeavyLightDecomposition(int n, const vector<pair<int, int>> &edges, int root = 0)
        : HeavyLightDecomposition(n, edges, vector<int>{root}) {}

    HeavyLightDecomposition(int n, const vector<pair<int, int>> &edges, vector<int> roots) : HeavyLightDecomposition(n) {
        append(edges, edges.size());
        build(std::move(roots));
    }

    explicit HeavyLightDecomposition(const vector<vector<int>> &g, int root = 0)
        : HeavyLightDecomposition(g, vector<int>{root}) {}

    HeavyLightDecomposition(const vector<vector<int>> &g, vector<int> roots) : HeavyLightDecomposition(g.size()) {
        G.offset = size_t(n) + 1;
        G.data.reserve(G.offset + 2ULL * n);
        G.data.resize(G.offset);
        for (int v = 0; v < n; ++v) {
            for ([[maybe_unused]] int u : g[v]) assert(0 <= u && u < n);
            G.data.insert(G.data.end(), g[v].begin(), g[v].end());
            G.data[v + 1] = G.data.size() - G.offset;
        }
        build(std::move(roots));
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        assert(u != v && queued < n - 1);
        chain[queued++] = {u, v};
        built = false;
    }

    void build(int root = 0) {
        if (n == 0) {
            built = true;
            return;
        }
        build(vector<int>{root});
    }

    void build(initializer_list<int> roots) {
        if (roots.size() <= 1) build(roots.size() ? *roots.begin() : 0);
        else build(vector<int>(roots));
    }

    void build(vector<int> roots) {
        built = true;
        if (n == 0) return;
        if (!G.offset || queued) append(chain, queued);
        queued = 0;
        distance_limit = 0;
        int c = 0, pos = 0;
        if (component_roots.size() > 1) tree_id.assign(n, 0);
        component_roots = std::move(roots);
        for (int root : component_roots) {
            assert(0 <= root && root < n && pos < n);
            decompose(root, c++, pos);
        }
        assert(pos == n);
        Chain path{};
        for (int i = 0; i < n; ++i) {
            if (chain[i].up != -2) path = {i, chain[i].up};
            chain[i] = path;
        }
    }

    int head(int v) const {
        assert(valid(v));
        return id_inv[chain[id[v]].first];
    }

    int component_root(int v) const {
        assert(valid(v));
        return component_roots[tree_id[v]];
    }

    bool is_ancestor(int u, int v) const {
        assert(valid(u) && valid(v));
        return id[u] <= id[v] && id[v] < id[u] + sub_size[u];
    }

    int lca(int u, int v) const {
        assert(valid(u) && valid(v) && tree_id[u] == tree_id[v]);
        int a = id[u], b = id[v];
        while (true) {
            if (a > b) swap(a, b);
            if (chain[b].first <= a) return id_inv[a];
            b = chain[b].up;
        }
    }

    int parent(int v) const {
        assert(valid(v));
        return par[v];
    }

    int edge_index(int v) const {
        assert(valid(v));
        return par[v] == -1 ? -1 : id[v];
    }

    int edge_index(int u, int v) const {
        assert(valid(u) && valid(v));
        if (par[u] == v) return id[u];
        if (par[v] == u) return id[v];
        return -1;
    }

    int ancestor(int v, int k) const {
        assert(valid(v));
        if (k < 0 || k > dep[v]) return -1;
        return ascend(id[v], k);
    }

    int dist(int u, int v) const {
        int w = lca(u, v);
        return (dep[u] - dep[w]) + (dep[v] - dep[w]);
    }

    int jump(int u, int v, int k) const {
        assert(valid(u) && valid(v));
        if (unsigned(k) > distance_limit || (component_roots.size() > 1 && tree_id[u] != tree_id[v])) return -1;
        if (!k) return u;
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
        assert(valid(a) && valid(b) && valid(c) && valid(d));
        if (tree_id[a] != tree_id[b] || tree_id[a] != tree_id[c] ||
            tree_id[a] != tree_id[d]) return {-1, -1};
        int ab = lca(a, b);
        int x = project(a, b, ab, c), y = project(a, b, ab, d);
        if (x == y) {
            if (!is_ancestor(x, c) && !is_ancestor(x, d)) return {-1, -1};
            if (!is_ancestor(lca(c, d), x)) return {-1, -1};
        }
        auto rank = [&](int v) { return is_ancestor(v, a) ? -id[v] : id[v]; };
        if (rank(x) > rank(y)) swap(x, y);
        return {x, y};
    }

    pair<int, int> subtree(int v, bool edge = false) const {
        assert(valid(v));
        return {id[v] + edge, id[v] + sub_size[v]};
    }

    int rerooted_lca(int u, int v, int root) const {
        return project(u, v, lca(u, v), root);
    }

    template<typename F>
    void rerooted_subtree(int v, int root, const F& f, bool edge = false) const {
        assert(valid(v) && valid(root) && tree_id[v] == tree_id[root]);
        int a = id[v], b = id[root];
        if (unsigned(b - a) >= unsigned(sub_size[v])) {
            int r = a + sub_size[v];
            if (a + edge < r) f(a + edge, r);
            return;
        }
        auto [begin, end] = component_roots.size() == 1
            ? pair<int, int>{edge, n} : subtree(component_root(root), edge);
        if (a == b) {
            if (begin < end) f(begin, end);
            return;
        }
        int i = b;
        while (chain[i].up > a) i = chain[i].up;
        int cl = chain[i].up == a ? chain[i].first : a + 1;
        int cr = b + 1 == end ? end : cl + sub_size[id_inv[cl]];
        if (begin < cl) f(begin, cl);
        if (cr < end) f(cr, end);
    }

    template<typename F>
    void path(int u, int v, const F &f, bool edge = false) const {
        assert(valid(u) && valid(v) && tree_id[u] == tree_id[v]);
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
        assert(valid(u) && valid(v) && tree_id[u] == tree_id[v]);
        int pending[numeric_limits<unsigned>::digits];
        int size = 0;
        int a = id[u], b = id[v];
        auto x = chain[a], y = chain[b];
        while (x.first != y.first) {
            if (a > b) {
                int l = x.first, r = a + 1;
                a = x.up;
                x = chain[a];
                f(l, r, true);
            } else {
                pending[size++] = b;
                b = y.up;
                y = chain[b];
            }
        }
        if (a <= b) {
            if (a + edge <= b) f(a + edge, b + 1, false);
        } else {
            f(b + edge, a + 1, true);
        }
        while (size) {
            int i = pending[--size];
            f(chain[i].first, i + 1, false);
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
