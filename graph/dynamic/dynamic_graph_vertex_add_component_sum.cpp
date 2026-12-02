using namespace std;

template<class T = long long>
struct RollbackUnionFindComponentSum {
    vector<int> parent_or_size;
    vector<T> subtree_sum;
    vector<pair<int, int>> history;

    explicit RollbackUnionFindComponentSum(int n, const vector<T> &a)
        : parent_or_size(n, -1), subtree_sum(a) {}

    int root(int v) const {
        while (parent_or_size[v] >= 0) v = parent_or_size[v];
        return v;
    }

    int snapshot() const {
        return (int)history.size();
    }

    void rollback(int snap) {
        while ((int)history.size() > snap) {
            auto [child, child_size] = history.back();
            history.pop_back();
            int parent = parent_or_size[child];
            parent_or_size[parent] -= child_size;
            parent_or_size[child] = child_size;
            __builtin_sub_overflow(subtree_sum[parent], subtree_sum[child], &subtree_sum[parent]);
        }
    }

    void unite(int a, int b) {
        a = root(a), b = root(b);
        if (a == b) return;
        if (parent_or_size[a] > parent_or_size[b]) swap(a, b);
        history.emplace_back(b, parent_or_size[b]);
        parent_or_size[a] += parent_or_size[b];
        parent_or_size[b] = a;
        __builtin_add_overflow(subtree_sum[a], subtree_sum[b], &subtree_sum[a]);
    }

    void add_value(int v, T x) {
        for (; v >= 0; v = parent_or_size[v])
            __builtin_add_overflow(subtree_sum[v], x, &subtree_sum[v]);
    }

    T get_sum(int v) const {
        return subtree_sum[root(v)];
    }
};

template<class T = long long>
struct DynamicGraphVertexAddComponentSum {
    struct Query {
        int type, u, v;
        T x;
    };
    struct EdgeEvent {
        int u, v;
    };

    int n, q, sz;
    vector<Query> queries;
    vector<T> initial;

    DynamicGraphVertexAddComponentSum(const vector<T> &a, int q)
        : n((int)a.size()), q(q), initial(a) {
        sz = 1;
        while (sz < q) sz <<= 1;
        queries.reserve(q);
    }

    void add_edge(int u, int v) {
        queries.push_back({0, u, v, 0});
    }

    void erase_edge(int u, int v) {
        queries.push_back({1, u, v, 0});
    }

    void add_vertex(int v, T x) {
        queries.push_back({2, v, 0, x});
    }

    void add_component_query(int v) {
        queries.push_back({3, v, 0, 0});
    }

    template<class F>
    void for_segment(int l, int r, const F &f) const {
        for (l += sz, r += sz; l < r; l >>= 1, r >>= 1) {
            if (l & 1) f(l++);
            if (r & 1) f(--r);
        }
    }

    vector<T> solve() {
        struct Interval {
            int l, r, u, v;
        };
        vector<Interval> intervals;
        int edge_count = 0;
        for (auto query : queries) edge_count += query.type == 0;
        intervals.reserve(edge_count);
        map<pair<int, int>, int> appear;
        for (int t = 0; t < q; ++t) {
            auto query = queries[t];
            if (query.type == 0) {
                appear[minmax(query.u, query.v)] = t;
            } else if (query.type == 1) {
                auto e = minmax(query.u, query.v);
                intervals.push_back({appear[e], t, e.first, e.second});
                appear.erase(e);
            }
        }
        for (auto &&[e, l] : appear) intervals.push_back({l, q, e.first, e.second});

        vector<size_t> edge_offset(2 * sz + 1);
        for (auto e : intervals)
            for_segment(e.l, e.r, [&](int k) { ++edge_offset[k + 1]; });
        for (int k = 0; k < 2 * sz; ++k) edge_offset[k + 1] += edge_offset[k];
        vector<EdgeEvent> seg_edges(edge_offset.back());
        auto cursor = edge_offset;
        for (auto e : intervals)
            for_segment(e.l, e.r, [&](int k) { seg_edges[cursor[k]++] = {e.u, e.v}; });

        RollbackUnionFindComponentSum<T> uf(n, initial);
        vector<T> ans;
        ans.reserve(q);
        auto dfs = [&](auto &&self, int k) -> void {
            int snap = uf.snapshot();
            for (size_t i = edge_offset[k]; i < edge_offset[k + 1]; ++i)
                uf.unite(seg_edges[i].u, seg_edges[i].v);
            if (k < sz) {
                self(self, k << 1);
                self(self, k << 1 | 1);
            } else if (k - sz < q) {
                const auto &query = queries[k - sz];
                if (query.type == 2) uf.add_value(query.u, query.x);
                if (query.type == 3) ans.push_back(uf.get_sum(query.u));
            }
            uf.rollback(snap);
        };
        dfs(dfs, 1);
        return ans;
    }
};

/**
 * @brief 動的グラフの頂点加算・連結成分総和 (オフライン)
 */
