#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_MINIMUM_SPANNING_TREES_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_COUNT_MINIMUM_SPANNING_TREES_CPP

#include "kruskal.cpp"
#include "count_spanning_trees.cpp"

template<class T>
mint count_minimum_spanning_trees(int n, vector<KruskalEdge<T>> edges) {
    assert(n >= 1);
    sort(edges.begin(), edges.end(), [](const auto &a, const auto &b) {
        return a.cost < b.cost;
    });
    UnionFind uf(n);
    vector<int> index(n, -1);
    mint answer = 1;
    for (int l = 0, r; l < int(edges.size()); l = r) {
        vector<int> roots;
        auto id = [&](int v) {
            if (index[v] == -1) {
                index[v] = roots.size();
                roots.push_back(v);
            }
            return index[v];
        };
        vector<pair<int, int>> contracted;
        for (r = l; r < int(edges.size()) && edges[r].cost == edges[l].cost; ++r) {
            int u = uf.root(edges[r].from), v = uf.root(edges[r].to);
            if (u != v) contracted.emplace_back(id(u), id(v));
        }

        int k = roots.size();
        UnionFind block(k);
        for (auto [u, v] : contracted) block.unite(u, v);
        vector<int> local(k), size(k);
        for (int v = 0; v < k; ++v) local[v] = size[block.root(v)]++;
        vector<vector<SpanningTreeEdge>> components(k);
        for (auto [u, v] : contracted)
            components[block.root(u)].push_back({local[u], local[v]});
        for (int v = 0; v < k; ++v) {
            if (size[v]) answer *= count_spanning_trees(size[v], components[v]);
            index[roots[v]] = -1;
        }
        for (auto [u, v] : contracted) uf.unite(roots[u], roots[v]);
        if (uf.count() == 1 || answer == mint(0)) break;
    }
    return uf.count() == 1 ? answer : mint(0);
}

#endif

/**
 * @brief 無向グラフの最小全域木数
 */
