#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_REROOTING_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_REROOTING_CPP

#include "../../graph/internal/csr.cpp"

template<class M>
class ReRooting {
public:
    using T = typename M::T;
    using U = typename M::U;

private:
    using Graph = graph_detail::CSR<graph_detail::CSRKind::undirected_edge_ids>;
    int n, width = 0;
    vector<pair<int, int>> edges;
    vector<pair<U, U>> weights;
    Graph graph;
    vector<int> incoming, order;

    void prepare() {
        graph = Graph(n, edges);
        incoming.assign(n, -1);
        order.reserve(n);
        order.push_back(0);
        for (int i = 0; i < int(order.size()); ++i) {
            int v = order[i];
            width = max(width, graph.start[v + 1] - graph.start[v]);
            for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
                int id = graph.elist[j];
                if (v && id == incoming[v] / 2) {
                    graph.elist[j] = v;
                    continue;
                }
                auto [a, b] = edges[id];
                int u = a == v ? b : a;
                assert(u != 0 && incoming[u] == -1);
                incoming[u] = 2 * id + (b == v);
                graph.elist[j] = u;
                order.push_back(u);
            }
        }
        assert(int(order.size()) == n);
        vector<pair<int, int>>().swap(edges);
    }

    T transfer(const T& value, int direction) const {
        const auto& [x, y] = weights[direction / 2];
        return M::g(value, direction % 2 ? y : x);
    }

public:
    explicit ReRooting(int n) : n(n) {
        assert(n >= 0 && n <= numeric_limits<int>::max() / 2 + 1);
        if (n) {
            edges.reserve(n - 1);
            weights.reserve(n - 1);
        }
    }

    int add_edge(int u, int v, const U& x) {
        return add_edge(u, v, x, x);
    }

    int add_edge(int u, int v, const U& x, const U& y) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        int id = weights.size();
        assert(id < n - 1);
        edges.emplace_back(u, v);
        weights.emplace_back(x, y);
        if (id == n - 2) prepare();
        return id;
    }

    pair<U, U>& edge_data(int id) {
        assert(0 <= id && id < int(weights.size()));
        return weights[id];
    }

    const pair<U, U>& edge_data(int id) const {
        assert(0 <= id && id < int(weights.size()));
        return weights[id];
    }

    vector<T> solve() const {
        if (!n) return {};
        assert(int(weights.size()) == n - 1);
        if (n == 1) return {M::e()};
        const auto& child = graph.elist;
        vector<T> dp(n, M::e());
        for (int i = n - 1; i > 0; --i) {
            int v = order[i];
            T value = M::e();
            bool first = true;
            for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
                int u = child[j];
                if (u == v) continue;
                value = first ? T(dp[u]) : M::f(value, dp[u]);
                first = false;
            }
            dp[v] = transfer(value, incoming[v]);
        }
        vector<T> prefix(width, M::e());
        for (int v : order) {
            int l = graph.start[v], r = graph.start[v + 1];
            if (v && l + 1 == r) continue;
            for (int j = l; j + 1 < r; ++j) {
                const T& item = dp[child[j]];
                prefix[j - l + 1] = j == l ? T(item) : M::f(prefix[j - l], item);
            }
            T suffix = M::e();
            for (int j = r; j > l;) {
                int u = child[--j];
                T next = j == r - 1 ? T(dp[u]) : M::f(dp[u], suffix);
                if (u != v) {
                    int direction = incoming[u] ^ 1;
                    if (j == l) dp[u] = transfer(suffix, direction);
                    else if (j == r - 1) dp[u] = transfer(prefix[j - l], direction);
                    else dp[u] = transfer(M::f(prefix[j - l], suffix), direction);
                }
                suffix = std::move(next);
            }
            dp[v] = std::move(suffix);
        }
        return dp;
    }
};

#endif

/**
 * @brief ReRooting(全方位木DP)
 */
