#ifndef FIRIEXP_LIBRARY_GRAPH_BASIC_RANGE_EDGE_GRAPH_CPP
#define FIRIEXP_LIBRARY_GRAPH_BASIC_RANGE_EDGE_GRAPH_CPP

#include "edge.cpp"

template<class T>
class RangeEdgeGraph {
    int n;
    vector<vector<edge<T>>> g;

    int down(int v) const { return v >= n ? v - n : n + v - 1; }
    int up(int v) const { return v >= n ? v - n : 2 * n + v - 2; }

    template<bool ToRange>
    void connect(int l, int r, int v, const T &w) {
        int cover[2 * numeric_limits<int>::digits], count = 0;
        auto add = [&](int node) {
            if constexpr (ToRange) cover[count++] = down(node);
            else {
                int u = up(node);
                g[u].emplace_back(u, v, w);
            }
        };
        if (l == 0 && r == n) add(1);
        else for (l += n, r += n; l < r; l /= 2, r /= 2) {
            if (l & 1) add(l++);
            if (r & 1) add(--r);
        }
        if constexpr (ToRange) {
            auto &row = g[v];
            if (row.size() + count > row.capacity())
                row.reserve(row.size() + max(row.size(), size_t(count)));
            for (int i = 0; i < count; ++i) row.emplace_back(v, cover[i], w);
        }
    }

    bool valid_range(int l, int r) const { return 0 <= l && l <= r && r <= n; }

public:
    explicit RangeEdgeGraph(int n) : n(n) {
        assert(0 <= n && n <= INT_MAX / 3);
        if (n < 2) {
            g.resize(n);
            return;
        }
        g.reserve(3 * n - 2);
        auto parent_edge = [&](int v) {
            g.emplace_back(1, edge<T>(up(v), up(v / 2), T(0)));
        };
        for (int v = n; v < 2 * n; ++v) parent_edge(v);
        for (int v = 1; v < n; ++v) {
            int u = down(v);
            auto &row = g.emplace_back();
            row.reserve(2);
            row.emplace_back(u, down(2 * v), T(0));
            row.emplace_back(u, down(2 * v + 1), T(0));
        }
        g.emplace_back();
        for (int v = 2; v < n; ++v) parent_edge(v);
    }

    void add_edge(int u, int v, T w) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        g[u].emplace_back(u, v, std::move(w));
    }

    void add_to_range(int u, int l, int r, T w) {
        assert(0 <= u && u < n && valid_range(l, r));
        connect<true>(l, r, u, w);
    }

    void add_from_range(int l, int r, int v, T w) {
        assert(0 <= v && v < n && valid_range(l, r));
        connect<false>(l, r, v, w);
    }

    void add_range_to_range(int l1, int r1, int l2, int r2, T w) {
        assert(valid_range(l1, r1) && valid_range(l2, r2));
        if (l1 == r1 || l2 == r2) return;
        assert(g.size() < (size_t)INT_MAX);
        int v = (int)g.size();
        g.emplace_back();
        connect<false>(l1, r1, v, T(0));
        connect<true>(l2, r2, v, w);
    }

    const vector<vector<edge<T>>> &graph() const { return g; }
};

#endif

/**
 * @brief 区間への辺を圧縮するグラフ
 */
