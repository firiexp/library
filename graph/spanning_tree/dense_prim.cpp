#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_DENSE_PRIM_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_DENSE_PRIM_CPP

#include "kruskal.cpp"

template<class T>
struct PrimResult {
    bool exists;
    T cost;
    vector<pair<int, int>> edges;
};

template<class Weight>
auto dense_prim(int n, Weight &&weight, optional<decay_t<decltype(weight(0, 0))>> absent = nullopt) {
    using T = decay_t<decltype(weight(0, 0))>;
    struct Candidate {
        int to, from;
        T cost;
    };
    PrimResult<T> res{true, T(0), {}};
    if (n <= 1) return res;
    res.edges.reserve(n - 1);
    Candidate small[32];
    vector<Candidate> large;
    if (n > 32) large.resize(n - 1);
    Candidate *edges = n > 32 ? large.data() : small;
    for (int i = 0; i < n - 1; ++i) edges[i] = {i + 1, -1, T(0)};
    int v = 0;
    for (int count = n - 1; count; --count) {
        T lowest(0);
        int pos = -1;
        for (int i = 0; i < count; ++i) {
            auto &e = edges[i];
            T w = weight(v, e.to);
            if ((!absent || w != *absent) && (e.from == -1 || w < e.cost)) {
                e.cost = w;
                e.from = v;
            }
            if (e.from != -1 && (pos == -1 || e.cost < lowest)) {
                lowest = e.cost;
                pos = i;
            }
        }
        if (pos == -1) return PrimResult<T>{false, T(0), {}};
        auto &best = edges[pos];
        v = best.to;
        res.edges.emplace_back(best.from, v);
        res.cost += lowest;
        best = edges[count - 1];
    }
    return res;
}

template<class T>
PrimResult<T> dense_prim(const vector<vector<T>> &a, optional<decay_t<T>> absent = nullopt) {
    int n = a.size();
    if (absent && n > 64 && n <= 32768) {
        size_t limit = size_t(n) * min(256, n / 4);
        vector<KruskalEdge<T>> edges;
        edges.reserve(limit + n);
        int i = 1;
        for (; i < n && edges.size() <= limit; ++i) {
            if (edges.size() > size_t(n) * 8 && edges.size() * 6 > size_t(i) * i) break;
            auto it = a[i].begin(), last = it + i;
            for (; (it = find_if(it, last, [&](T x) { return x != *absent; })) != last; ++it) {
                int j = it - a[i].begin();
                edges.emplace_back(i, j, *it, (i << 16) | j);
            }
        }
        if (i == n) {
            auto mst = kruskal(n, std::move(edges));
            PrimResult<T> res{mst.exists, mst.cost, {}};
            res.edges.reserve(mst.edge_id.size());
            for (int id : mst.edge_id) res.edges.emplace_back(id >> 16, id & 65535);
            return res;
        }
    }
    return dense_prim(a.size(), [&](int i, int j) { return a[i][j]; }, absent);
}

#endif

/**
 * @brief 密グラフの最小全域木(Prim法)
 */
