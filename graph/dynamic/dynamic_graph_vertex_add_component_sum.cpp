#ifndef FIRIEXP_LIBRARY_GRAPH_DYNAMIC_DYNAMIC_GRAPH_VERTEX_ADD_COMPONENT_SUM_CPP
#define FIRIEXP_LIBRARY_GRAPH_DYNAMIC_DYNAMIC_GRAPH_VERTEX_ADD_COMPONENT_SUM_CPP

#include "../internal/edge_timeline.cpp"

template<class T = long long>
struct RollbackUnionFindComponentSum {
    vector<int> parent_or_size;
    vector<T> subtree_sum;
    vector<pair<int, int>> history;

private:
    template<bool sub = false>
    static void update(T &x, T y) {
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (sub) __builtin_sub_overflow(x, y, &x);
        else __builtin_add_overflow(x, y, &x);
#else
        using U = make_unsigned_t<T>;
        U z = sub ? U(x) - U(y) : U(x) + U(y);
        if constexpr (is_signed_v<T>) {
            if (z > (U(-1) >> 1)) {
                x = T(-1 - T(U(~z)));
                return;
            }
        }
        x = T(z);
#endif
    }

public:
    explicit RollbackUnionFindComponentSum(int n, const vector<T> &a)
        : parent_or_size(n, -1), subtree_sum(a) {
        assert(n >= 0 && size_t(n) == a.size());
    }

    int root(int v) const {
        assert(0 <= v && v < int(parent_or_size.size()));
        while (parent_or_size[v] >= 0) v = parent_or_size[v];
        return v;
    }

    int snapshot() const {
        return (int)history.size();
    }

    void rollback(int snap) {
        assert(0 <= snap && snap <= int(history.size()));
        while ((int)history.size() > snap) {
            auto [child, child_size] = history.back();
            history.pop_back();
            int parent = parent_or_size[child];
            parent_or_size[parent] -= child_size;
            parent_or_size[child] = child_size;
            update<true>(subtree_sum[parent], subtree_sum[child]);
        }
    }

    void unite(int a, int b) {
        a = root(a), b = root(b);
        if (a == b) return;
        if (parent_or_size[a] > parent_or_size[b]) swap(a, b);
        history.emplace_back(b, parent_or_size[b]);
        parent_or_size[a] += parent_or_size[b];
        parent_or_size[b] = a;
        update(subtree_sum[a], subtree_sum[b]);
    }

    void add_value(int v, T x) {
        assert(0 <= v && v < int(parent_or_size.size()));
        for (; v >= 0; v = parent_or_size[v]) update(subtree_sum[v], x);
    }

    T get_sum(int v) const {
        return subtree_sum[root(v)];
    }
};

template<class T = long long>
class DynamicGraphVertexAddComponentSum {
    struct Action {
        int v;
        bool sum;
        T x;
    };

    int n, q, used = 0, count = 0;
    vector<T> initial;
    vector<Action> actions;
    vector<int> ends;
    bool edges_changed = true;
    graph_detail::EdgeTimeline timeline;

public:
    DynamicGraphVertexAddComponentSum(const vector<T> &a, int q)
        : n((int)a.size()), q(q), initial(a), timeline(q) {
        assert(a.size() <= size_t(INT32_MAX));
        actions.reserve(q);
    }

    void add_edge(int u, int v) {
        assert(used < q && 0 <= u && u < n && 0 <= v && v < n);
        timeline.insert(ends.size(), u, v);
        edges_changed = true;
        ++used;
    }

    void erase_edge(int u, int v) {
        assert(used < q && 0 <= u && u < n && 0 <= v && v < n);
        timeline.erase(ends.size(), u, v);
        edges_changed = true;
        ++used;
    }

    void add_vertex(int v, T x) {
        assert(used < q && 0 <= v && v < n);
        actions.push_back({v, false, x});
        ++used;
    }

    void add_component_query(int v) {
        assert(used < q && 0 <= v && v < n);
        actions.push_back({v, true, 0});
        if (edges_changed) ends.push_back(actions.size());
        else ends.back() = actions.size();
        edges_changed = false;
        ++count;
        ++used;
    }

    vector<T> solve() {
        assert(used == q);
        if (!count) return {};
        while (timeline.sz / 2 >= int(ends.size())) timeline.sz /= 2;
        timeline.q = timeline.sz;
        timeline.build(false);

        RollbackUnionFindComponentSum<T> uf(n, initial);
        vector<T> ans;
        ans.reserve(count);
        int snapshots[31], top = 0, cur = 0;
        timeline.dfs(
            [&](int, const auto &edges) {
                snapshots[top++] = uf.snapshot();
                for (auto [u, v] : edges) uf.unite(u, v);
            },
            [&](int, const auto &) {
                uf.rollback(snapshots[--top]);
            },
            [&](int t) {
                if (t >= int(ends.size())) return;
                for (; cur < ends[t]; ++cur) {
                    const auto &op = actions[cur];
                    if (op.sum) ans.push_back(uf.get_sum(op.v));
                    else uf.add_value(op.v, op.x);
                }
            }
        );
        assert(top == 0 && cur == ends.back() && int(ans.size()) == count);
        return ans;
    }
};

#endif

/**
 * @brief 動的グラフの頂点加算・連結成分総和 (オフライン)
 */
