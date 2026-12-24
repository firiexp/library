#ifndef FIRIEXP_LIBRARY_GRAPH_BASIC_EULERIAN_TRAIL_CPP
#define FIRIEXP_LIBRARY_GRAPH_BASIC_EULERIAN_TRAIL_CPP

template<bool directed>
struct EulerianTrail {
    struct Edge {
        int from, to;
    };

    struct Result {
        bool exists;
        vector<int> vertices;
        vector<int> edge_ids;
    };

    int n;
    vector<Edge> edges;
    vector<vector<pair<int, int>>> g;

    explicit EulerianTrail(int n) : n(n), g(n) {}

    int add_edge(int from, int to) {
        assert(0 <= from && from < n && 0 <= to && to < n);
        assert(edges.size() < size_t(numeric_limits<int>::max()));
        int id = (int)edges.size();
        edges.push_back({from, to});
        g[from].push_back({to, id});
        if constexpr (!directed) g[to].push_back({from, id});
        return id;
    }

    Result solve() const {
        return solve_impl(-1);
    }

    Result solve(int start) const {
        if (start < 0 || start >= n) return {false, {}, {}};
        return solve_impl(start);
    }

private:
    Result solve_impl(int requested_start) const {
        size_t m = edges.size();
        if (m == 0) {
            return {true, {requested_start < 0 ? 0 : requested_start}, {}};
        }
        if (requested_start >= 0 && g[requested_start].empty()) return {false, {}, {}};

        vector<unsigned> ptr;
        int start = -1;
        if constexpr (directed) {
            ptr.assign(n, 0);
            for (const auto &e : edges) ++ptr[e.to];
            int plus = 0, minus = 0;
            for (int v = 0; v < n; ++v) {
                int diff = int(g[v].size()) - int(ptr[v]);
                ptr[v] = 0;
                if (diff == 1) {
                    start = v;
                    ++plus;
                } else if (diff == -1) {
                    ++minus;
                } else if (diff != 0) {
                    return {false, {}, {}};
                }
            }
            if (!((plus == 1 && minus == 1) || (plus == 0 && minus == 0))) {
                return {false, {}, {}};
            }
            if (requested_start >= 0 && plus == 1 && start != requested_start) return {false, {}, {}};
        } else {
            int odd = 0;
            for (int v = 0; v < n; ++v) {
                if (g[v].size() & 1) {
                    start = v;
                    ++odd;
                }
            }
            if (!(odd == 0 || odd == 2)) return {false, {}, {}};
            if (requested_start >= 0 && odd == 2 && !(g[requested_start].size() & 1)) return {false, {}, {}};
        }
        if (requested_start >= 0) {
            start = requested_start;
        } else if (start == -1) {
            for (int v = 0; v < n; ++v) {
                if (!g[v].empty()) {
                    start = v;
                    break;
                }
            }
        }

        vector<unsigned char> used;
        if constexpr (!directed) {
            ptr.assign(n, 0);
            used.assign(m, 0);
        }
        size_t top = 0, right = min<size_t>(m, 4096);
        vector<int> vertices(right + 1), edge_ids(right);
        vertices[0] = start;
        while (true) {
            while (top < right) {
                int v = vertices[top];
                if constexpr (!directed) {
                    while (ptr[v] < g[v].size() && used[g[v][ptr[v]].second]) ++ptr[v];
                }
                if (ptr[v] == g[v].size()) {
                    if (top == 0) return {false, {}, {}};
                    vertices[right--] = v;
                    edge_ids[right] = edge_ids[--top];
                } else {
                    auto [to, id] = g[v][ptr[v]++];
                    if constexpr (!directed) used[id] = 1;
                    edge_ids[top] = id;
                    vertices[++top] = to;
                }
            }

            size_t filled = edge_ids.size();
            if (filled == m) break;
            size_t extra = min(filled, m - filled);
            vertices.reserve(m + 1);
            edge_ids.reserve(m);
            vertices.resize(filled + extra + 1);
            edge_ids.resize(filled + extra);
            if (top < filled) {
                std::move_backward(vertices.begin() + top + 1, vertices.begin() + filled + 1, vertices.end());
                std::move_backward(edge_ids.begin() + top, edge_ids.begin() + filled, edge_ids.end());
            }
            right = top + extra;
        }
        return {true, std::move(vertices), std::move(edge_ids)};
    }
};

#endif

/**
 * @brief オイラー路(Eulerian Trail)
 */
