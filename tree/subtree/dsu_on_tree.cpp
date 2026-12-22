#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_DSU_ON_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_DSU_ON_TREE_CPP

class DSUonTree {
    struct Vertex {
        int degree = 0, parent = 0, heavy = -1;
    };

    template<class ADD, class QUERY, class CLEAR>
    void run(ADD &add, QUERY &query, CLEAR clear) const {
        assert((int)order.size() == n);
        int r = n;
        for (int i = n - 1; i >= 0; --i) {
            int v = order[i], size = sub_size[v];
            if (size == 1) {
                clear(i + 1, r);
                r = i + 1;
            }
            add(v);
            while (r < i + size) add(order[r++]);
            query(v);
        }
        clear(0, r);
    }

public:
    int n, root = 0;
    vector<pair<int, int>> edges;
    vector<int> sub_size, order, dfn;

    explicit DSUonTree(int n = 0) : n(n) {
        assert(n >= 0);
        if (n) edges.reserve(n - 1);
    }

    template<class G>
    explicit DSUonTree(const vector<vector<G>> &g, int root = 0) : DSUonTree((int)g.size()) {
        size_t m = 0;
        for (const auto &row : g) m += row.size();
        bool single = m == size_t(n - 1);
        for (int v = 0; v < n; ++v) {
            for (int u : g[v]) {
                if (single || v < u) add_edge(v, u);
            }
        }
        build(root);
    }

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        assert((int)edges.size() < n - 1);
        edges.emplace_back(u, v);
    }

    void build(int root = 0) {
        if (n == 0) return;
        assert(0 <= root && root < n && (int)edges.size() == n - 1);
        this->root = root;
        sub_size.assign(n, 1);
        vector<Vertex> data(n);
        for (auto [u, v] : edges) {
            ++data[u].degree;
            ++data[v].degree;
            data[u].parent ^= v;
            data[v].parent ^= u;
        }
        order.clear();
        order.reserve(n);
        for (int i = 0; i < n; ++i) {
            int v = i;
            while (v != root && data[v].degree == 1) {
                data[v].degree = 0;
                order.push_back(v);
                int p = data[v].parent;
                int &heavy = data[p].heavy;
                if (heavy == -1 || sub_size[v] > sub_size[heavy]) heavy = v;
                sub_size[p] += sub_size[v];
                data[p].parent ^= v;
                --data[p].degree;
                v = p;
            }
        }
        assert((int)order.size() == n - 1);
        order.push_back(root);
        dfn.resize(n);
        dfn[root] = 0;
        for (int i = n - 2; i >= 0; --i) {
            int v = order[i], p = data[v].parent;
            if (data[p].heavy == v) {
                dfn[v] = dfn[p] + 1;
            } else {
                int &used = data[p].degree;
                used += sub_size[v];
                dfn[v] = dfn[p] + sub_size[p] - used;
            }
        }
        for (int v = 0; v < n; ++v) order[dfn[v]] = v;
    }

    int idx(int v) const {
        assert(0 <= v && v < n && (int)dfn.size() == n);
        return dfn[v];
    }

    int begin(int v) const { return idx(v); }
    int end(int v) const {
        int l = idx(v);
        return l + sub_size[v];
    }

    template<class ADD, class QUERY, class REMOVE>
    void run_add_remove(ADD add, QUERY query, REMOVE remove) const {
        run(add, query, [&](int l, int r) {
            for (int i = l; i < r; ++i) remove(order[i]);
        });
    }

    template<class ADD, class QUERY, class RESET>
    void run_add_reset(ADD add, QUERY query, RESET reset) const {
        run(add, query, [&](int, int) { reset(); });
    }
};

#endif

/**
 * @brief DSU on Tree
 */
