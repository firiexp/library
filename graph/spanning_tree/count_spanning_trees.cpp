#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_SPANNING_TREES_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_SPANNING_TREES_CPP

#include "../../math/modular/modint.cpp"
#include "../../math/linear_algebra/matrix_determinant.cpp"
#include "../../datastructure/unionfind/unionfind.cpp"

struct SpanningTreeEdge {
    int u, v;
    mint weight = 1;
};

namespace spanning_tree_detail {
inline mint reduce(const vector<SpanningTreeEdge> &edges, vector<int> &degree,
                   int &k, vector<int> &index, vector<SpanningTreeEdge> &paths) {
    int n = degree.size();
    mint factor = 1;
    vector<int> edge_xor(n);
    for (int id = 0; id < int(edges.size()); ++id) {
        auto [u, v, weight] = edges[id];
        if (u != v) {
            edge_xor[u] ^= id;
            edge_xor[v] ^= id;
        }
    }
    int live = n;
    for (int start = 0; start < n; ++start) {
        int v = start;
        while (degree[v] == 1) {
            int id = edge_xor[v];
            const auto &e = edges[id];
            int u = v ^ e.u ^ e.v;
            factor *= e.weight;
            degree[v] = 0;
            --live;
            edge_xor[u] ^= id;
            if (--degree[u] == 0) {
                k = 1;
                return live == 1 ? factor : mint(0);
            }
            v = u;
        }
    }
    if (factor == mint(0)) return 0;
    index.assign(n, -1);
    k = 0;
    for (int v = 0; v < n; ++v) if (degree[v] > 2) index[v] = k++;
    if (k == 0) {
        int root = find(degree.begin(), degree.end(), 2) - degree.begin();
        assert(root < n);
        index[root] = k++;
    }
    int pending = live - k;
    if (!pending) return factor;
    UnionFind forced(k);
    vector<mint> splits;
    for (int id = 0; pending && id < int(edges.size()); ++id) {
        auto [u, v, weight] = edges[id];
        if (u == v || !degree[u] || !degree[v]) continue;
        if (index[u] == -1) swap(u, v);
        if (index[u] == -1 || index[v] != -1) continue;
        int edge = id;
        mint joined = weight, split = 1;
        while (index[v] == -1) {
            assert(degree[v] == 2);
            edge ^= edge_xor[v];
            const auto &e = edges[edge];
            split = split * e.weight + joined;
            joined *= e.weight;
            degree[v] = 0;
            --pending;
            v ^= e.u ^ e.v;
        }
        if (split == mint(0)) {
            if (joined == mint(0) || !forced.unite(index[u], index[v])) return 0;
            factor *= joined;
        } else {
            factor *= split;
            if (u != v && joined != mint(0)) {
                paths.push_back({u, v, joined});
                splits.push_back(split);
            }
        }
    }
    if (pending || factor == mint(0)) return 0;
    if (!paths.empty()) {
        vector<mint> prefix(paths.size());
        mint prod = 1;
        for (size_t i = 0; i < paths.size(); ++i) {
            prefix[i] = prod;
            prod *= splits[i];
        }
        mint inv = prod.pow(mint::get_mod() - 2);
        for (size_t i = paths.size(); i-- > 0;) {
            paths[i].weight *= inv * prefix[i];
            inv *= splits[i];
        }
    }
    if (forced.count() < k) {
        vector<int> label(k, -1);
        k = 0;
        for (int &v : index) if (v >= 0) {
            int root = forced.root(v);
            if (label[root] == -1) label[root] = k++;
            v = label[root];
        }
    }
    return factor;
}
}

inline mint count_spanning_trees(int n, const vector<SpanningTreeEdge> &edges) {
    assert(n >= 1);
    assert(edges.size() <= size_t(numeric_limits<int>::max()));
    vector<int> degree(n);
    for (auto [u, v, weight] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) continue;
        ++degree[u];
        ++degree[v];
    }
    if (n == 1) return 1;
    int low = *min_element(degree.begin(), degree.end());
    if (low == 0) return 0;
    mint factor = 1;
    int k = n;
    vector<int> index;
    vector<SpanningTreeEdge> paths;
    if (low <= 2) {
        factor = spanning_tree_detail::reduce(edges, degree, k, index, paths);
        if (k == 1 || factor == mint(0)) return factor;
    }
    auto collect = [&](auto add) {
        if (index.empty()) {
            for (const auto &e : edges) if (e.u != e.v) add(e.u, e.v, e.weight);
            return;
        }
        auto mapped = [&](const auto &list) {
            for (const auto &e : list) {
                int u = index[e.u], v = index[e.v];
                if (u >= 0 && v >= 0 && u != v) add(u, v, e.weight);
            }
        };
        mapped(edges);
        mapped(paths);
    };
    if (low == 1 || 1ULL * k * k > 32ULL * edges.size()) {
        UnionFind components(k);
        vector<pair<int, int>> order(k);
        for (int i = 0; i < k; ++i) order[i].second = i;
        collect([&](int u, int v, mint) {
            components.unite(u, v);
            ++order[u].first;
            ++order[v].first;
        });
        if (components.count() != 1) return 0;
        sort(order.begin(), order.end());
        vector<int> rank(k);
        for (int i = 0; i < k; ++i) rank[order[i].second] = i;
        if (index.empty()) index = std::move(rank);
        else for (int &v : index) if (v >= 0) v = rank[v];
    }
    vector<vector<mint>> matrix(k, vector<mint>(k));
    if (1ULL * k * k > 2ULL * edges.size()) {
        collect([&](int u, int v, mint w) {
            matrix[u][u] += w;
            matrix[v][v] += w;
            matrix[u][v] -= w;
            matrix[v][u] -= w;
        });
    } else {
        collect([&](int u, int v, mint w) { matrix[u][v] += w; });
        for (int i = 0; i < k; ++i) {
            for (int j = i + 1; j < k; ++j) {
                mint w = matrix[i][j] + matrix[j][i];
                matrix[i][i] += w;
                matrix[j][j] += w;
                matrix[i][j] = matrix[j][i] = -w;
            }
        }
    }
    matrix.pop_back();
    for (auto &row : matrix) row.pop_back();
    return factor * matrix_determinant(std::move(matrix));
}

#endif

/**
 * @brief 無向グラフの全域木数
 */
