#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHORDAL_GRAPH_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_CHORDAL_GRAPH_CPP

#include "../internal/csr.cpp"

struct ChordalResult {
    bool chordal;
    vector<int> peo;
    vector<int> induced_cycle;
};

namespace chordal_graph_detail {
using Graph = graph_detail::CSR<graph_detail::CSRKind::undirected>;

inline Graph make_graph(int n, const vector<pair<int, int>> &edges) {
    assert(n >= 0 && edges.size() <= size_t(numeric_limits<int>::max() / 2));
    assert(all_of(edges.begin(), edges.end(), [n](auto e) {
        auto [u, v] = e;
        return 0 <= u && u < n && 0 <= v && v < n && u != v;
    }));
    return Graph(n, edges);
}

inline ChordalResult recognize(const Graph &graph) {
    const auto &offset = graph.start;
    const auto &adjacent = graph.elist;
    int n = int(offset.size() - 1);
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    if (adjacent.empty()) return {true, std::move(order), {}};
    vector<int> head(n), weight(n), parent(n);
    auto index = order;
    for (int i = 0; i < n; ++i) {
        int v = order[i];
        for (int j = offset[v]; j < offset[v + 1]; ++j) {
            int u = adjacent[j];
            if (index[u] <= i) continue;
            int &first = head[weight[u]++];
            int pos = max(first, i + 1);
            first = pos + 1;
            int w = order[pos];
            swap(order[pos], order[index[u]]);
            swap(index[w], index[u]);
            parent[u] = v;
        }
    }

    if (none_of(weight.begin(), weight.end(), [](int x) { return x >= 2; })) {
        reverse(order.begin(), order.end());
        return {true, std::move(order), {}};
    }
    auto &next = parent;
    fill(head.begin(), head.end(), -1);
    for (int v = 0; v < n; ++v) {
        if (weight[v] < 2) continue;
        int p = parent[v];
        next[v] = head[p];
        head[p] = v;
    }
    auto &marked = weight;
    fill(marked.begin(), marked.end(), -1);
    int bad = -1, left = -1, right = -1;
    for (int p : order) {
        if (bad != -1 && index[p] >= index[bad]) break;
        if (head[p] == -1) continue;
        for (int j = offset[p]; j < offset[p + 1]; ++j) marked[adjacent[j]] = p;
        for (int v = head[p]; v != -1; v = next[v]) {
            if (bad != -1 && index[bad] < index[v]) continue;
            for (int j = offset[v]; j < offset[v + 1]; ++j) {
                int u = adjacent[j];
                if (index[u] < index[p] && marked[u] != p) {
                    bad = v;
                    left = u;
                    right = p;
                    break;
                }
            }
        }
    }
    if (bad == -1) {
        reverse(order.begin(), order.end());
        return {true, std::move(order), {}};
    }

    fill(parent.begin(), parent.end(), -1);
    parent[bad] = -2;
    for (int j = offset[bad]; j < offset[bad + 1]; ++j) parent[adjacent[j]] = -2;
    parent[right] = -1;
    parent[left] = left;
    order.clear();
    order.push_back(left);
    for (size_t i = 0; i < order.size() && parent[right] == -1; ++i) {
        int v = order[i];
        for (int j = offset[v]; j < offset[v + 1]; ++j) {
            int u = adjacent[j];
            if (parent[u] != -1) continue;
            parent[u] = v;
            order.push_back(u);
        }
    }
    assert(parent[right] >= 0);
    auto &cycle = order;
    cycle.clear();
    cycle.push_back(bad);
    for (int v = right; v != left; v = parent[v]) cycle.push_back(v);
    cycle.push_back(left);
    return {false, {}, std::move(cycle)};
}

}

inline ChordalResult recognize_chordal(int n, const vector<pair<int, int>> &edges) {
    return chordal_graph_detail::recognize(chordal_graph_detail::make_graph(n, edges));
}

struct ChordalColoringResult {
    bool chordal;
    int color_count;
    vector<int> color, max_clique, induced_cycle;
};

inline ChordalColoringResult chordal_coloring(int n, const vector<pair<int, int>> &edges) {
    auto graph = chordal_graph_detail::make_graph(n, edges);
    auto result = chordal_graph_detail::recognize(graph);
    if (!result.chordal) return {false, 0, {}, {}, std::move(result.induced_cycle)};
    vector<int> color(n, -1), marker(n, -1);
    int color_count = 0, clique_size = 0, best = -1;
    for (int i = n - 1; i >= 0; --i) {
        int v = result.peo[i], degree = 1;
        for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
            int u = graph.elist[j];
            if (color[u] == -1) continue;
            marker[color[u]] = v;
            ++degree;
        }
        int c = 0;
        while (marker[c] == v) ++c;
        color[v] = c;
        color_count = max(color_count, c + 1);
        if (degree > clique_size) {
            clique_size = degree;
            best = i;
        }
    }
    vector<int> clique;
    if (best != -1) {
        clique.reserve(clique_size);
        int v = result.peo[best];
        clique.push_back(v);
        for (int i = best + 1; i < n; ++i) marker[result.peo[i]] = n;
        for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
            int u = graph.elist[j];
            if (marker[u] == n) clique.push_back(u);
        }
    }
    return {true, color_count, std::move(color), std::move(clique), {}};
}

struct ChordalIndependentSetResult {
    bool chordal;
    vector<int> independent_set;
    vector<vector<int>> clique_partition;
    vector<int> induced_cycle;
};

inline ChordalIndependentSetResult chordal_independent_set(int n, const vector<pair<int, int>> &edges) {
    auto graph = chordal_graph_detail::make_graph(n, edges);
    auto result = chordal_graph_detail::recognize(graph);
    if (!result.chordal) return {false, {}, {}, std::move(result.induced_cycle)};
    vector<char> removed(n);
    vector<int> independent_set;
    vector<vector<int>> clique_partition;
    independent_set.reserve(n);
    clique_partition.reserve(n);
    vector<int> clique;
    for (int v : result.peo) {
        if (removed[v]) continue;
        independent_set.push_back(v);
        removed[v] = true;
        clique.clear();
        clique.push_back(v);
        for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
            int u = graph.elist[j];
            if (removed[u]) continue;
            removed[u] = true;
            clique.push_back(u);
        }
        clique_partition.push_back(clique);
    }
    return {true, std::move(independent_set), std::move(clique_partition), {}};
}

#endif

/**
 * @brief 弦グラフ判定、完全除去順序・誘導閉路の復元
 */
