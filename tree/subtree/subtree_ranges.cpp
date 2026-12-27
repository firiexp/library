#ifndef FIRIEXP_LIBRARY_TREE_SUBTREE_SUBTREE_RANGES_CPP
#define FIRIEXP_LIBRARY_TREE_SUBTREE_SUBTREE_RANGES_CPP

#include "../../graph/internal/csr.cpp"

inline vector<pair<int, int>> subtree_ranges(const vector<int>& parent) {
    int n = parent.size();
    if (!n) return {};
    assert(parent[0] == -1);
    vector<pair<int, int>> ranges(n, {1, 0});
    for (int v = n - 1; v > 0; --v) {
        assert(0 <= parent[v] && parent[v] < v);
        ranges[parent[v]].first += ranges[v].first;
    }
    ranges[0] = {0, 1};
    for (int v = 1; v < n; ++v) {
        int& next = ranges[parent[v]].second;
        int size = ranges[v].first;
        ranges[v] = {next, next + 1};
        next += size;
    }
    return ranges;
}

inline vector<pair<int, int>> subtree_ranges(int n, const vector<pair<int, int>>& edges, int root = 0) {
    if (!n) return {};
    assert(0 <= root && root < n);
    assert((int)edges.size() == n - 1);
    graph_detail::CSR<graph_detail::CSRKind::undirected_edge_ids> g(n, edges);
    vector<pair<int, int>> ranges(n, {-1, 0});
    vector<int> stack;
    stack.reserve(n);
    stack.push_back(root);
    int pos = 0;
    while (!stack.empty()) {
        int v = stack.back();
        stack.pop_back();
        if (v < 0) {
            ranges[~v].second = pos;
            continue;
        }
        ranges[v].first = pos++;
        stack.push_back(~v);
        for (int i = g.start[v + 1]; i > g.start[v];) {
            auto [a, b] = edges[g.elist[--i]];
            int u = a == v ? b : a;
            if (ranges[u].first == -1) stack.push_back(u);
        }
    }
    return ranges;
}

#endif

/**
 * @brief 部分木の区間クエリ変換
 */
