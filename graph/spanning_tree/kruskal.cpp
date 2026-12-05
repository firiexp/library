#ifndef FIRIEXP_LIBRARY_GRAPH_KRUSKAL_CPP
#define FIRIEXP_LIBRARY_GRAPH_KRUSKAL_CPP

#include "../../datastructure/unionfind/unionfind.cpp"

template <class T>
struct KruskalEdge {
    int from, to, idx;
    T cost;

    KruskalEdge(int from, int to, T cost, int idx = -1) : from(from), to(to), idx(idx), cost(cost) {}
};

template <class T>
struct KruskalResult {
    bool exists;
    T cost;
    vector<int> edge_id;
};

template <class T>
KruskalResult<T> kruskal(int n, vector<KruskalEdge<T>> edges) {
    for (int i = 0; i < (int)edges.size(); ++i) {
        if (edges[i].idx == -1) edges[i].idx = i;
    }
    sort(edges.begin(), edges.end(), [](const KruskalEdge<T> &a, const KruskalEdge<T> &b) {
        if (a.cost != b.cost) return a.cost < b.cost;
        return a.idx < b.idx;
    });

    UnionFind uf(n);
    T cost = T(0);
    vector<int> edge_id;
    edge_id.reserve(max(0, n - 1));
    for (auto &&e : edges) {
        if (!uf.unite(e.from, e.to)) continue;
        cost += e.cost;
        edge_id.push_back(e.idx);
    }
    if ((int)edge_id.size() != max(0, n - 1)) return {false, T(0), {}};
    return {true, cost, std::move(edge_id)};
}

#endif

/**
 * @brief 最小全域木(Kruskal法)
 */
