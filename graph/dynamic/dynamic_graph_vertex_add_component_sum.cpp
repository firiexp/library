#ifndef FIRIEXP_LIBRARY_GRAPH_DYNAMIC_DYNAMIC_GRAPH_VERTEX_ADD_COMPONENT_SUM_CPP
#define FIRIEXP_LIBRARY_GRAPH_DYNAMIC_DYNAMIC_GRAPH_VERTEX_ADD_COMPONENT_SUM_CPP


#include "../internal/edge_timeline.cpp"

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
    int n, q;
    vector<Query> queries;
    vector<T> initial;

    DynamicGraphVertexAddComponentSum(const vector<T> &a, int q)
        : n((int)a.size()), q(q), initial(a) {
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

    vector<T> solve() {
        vector<int> actions;
        actions.reserve(q);
        for (int i = 0; i < q; ++i)
            if (queries[i].type >= 2) actions.push_back(i);
        graph_detail::EdgeTimeline timeline(actions.size());
        int time = 0;
        for (const auto &query : queries) {
            if (query.type == 0) timeline.insert(time, query.u, query.v);
            else if (query.type == 1) timeline.erase(time, query.u, query.v);
            else ++time;
        }
        timeline.build(false);

        RollbackUnionFindComponentSum<T> uf(n, initial);
        vector<T> ans;
        ans.reserve(actions.size());
        vector<int> snapshots;
        timeline.dfs(
            [&](int, const auto &edges) {
                snapshots.push_back(uf.snapshot());
                for (auto [u, v] : edges) uf.unite(u, v);
            },
            [&](int, const auto &) {
                uf.rollback(snapshots.back());
                snapshots.pop_back();
            },
            [&](int t) {
                const auto &query = queries[actions[t]];
                if (query.type == 2) uf.add_value(query.u, query.x);
                else ans.push_back(uf.get_sum(query.u));
            }
        );
        return ans;
    }
};

#endif

/**
 * @brief 動的グラフの頂点加算・連結成分総和 (オフライン)
 */
