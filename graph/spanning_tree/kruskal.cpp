#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_KRUSKAL_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_KRUSKAL_CPP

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

namespace kruskal_detail {
template<class T, class Key>
void stable_sort_by(vector<KruskalEdge<T>> &edges, vector<KruskalEdge<T>> &tmp, Key key) {
    int m = edges.size();
    auto lo = key(edges[0]), hi = lo;
    int descents = 0, split = 0;
    for (int i = 1; i < m; ++i) {
        auto x = key(edges[i]);
        if (key(edges[i - 1]) > x) {
            ++descents;
            split = i;
        }
        lo = min(lo, x);
        hi = max(hi, x);
    }
    if (!descents) return;
    if (descents == m - 1) {
        reverse(edges.begin(), edges.end());
        return;
    }
    if (descents == 1) {
        inplace_merge(edges.begin(), edges.begin() + split, edges.end(),
            [&](const auto &a, const auto &b) { return key(a) < key(b); });
        return;
    }
    using U = conditional_t<(sizeof(lo) <= 4), unsigned, unsigned long long>;
    U span = U(hi) - U(lo);
    if (tmp.empty()) tmp.assign(m, edges[0]);
    for (int shift = 0; span; shift += 11, span >>= 11) {
        auto digit = [&](const KruskalEdge<T> &e) {
            return ((U(key(e)) - U(lo)) >> shift) & 2047;
        };
        int pos[2049] = {};
        for (const auto &e : edges) ++pos[digit(e) + 1];
        if (pos[1] == m) continue;
        for (int i = 1; i < 2048; ++i) pos[i] += pos[i - 1];
        for (const auto &e : edges) tmp[pos[digit(e)]++] = e;
        edges.swap(tmp);
    }
}
}

template <class T>
KruskalResult<T> kruskal(int n, vector<KruskalEdge<T>> edges) {
    int m = edges.size();
    bool ordered = true;
    for (int i = 0; i < m; ++i) {
        if (edges[i].idx == -1) edges[i].idx = i;
        if (i && edges[i - 1].idx > edges[i].idx) ordered = false;
    }
    auto compare = [](const auto &a, const auto &b) {
        return a.cost != b.cost ? a.cost < b.cost : a.idx < b.idx;
    };
    if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
        if (m >= 1024) {
            vector<KruskalEdge<T>> tmp;
            if (!ordered) kruskal_detail::stable_sort_by(edges, tmp, [](const auto &e) { return e.idx; });
            kruskal_detail::stable_sort_by(edges, tmp, [](const auto &e) { return e.cost; });
        } else sort(edges.begin(), edges.end(), compare);
    } else sort(edges.begin(), edges.end(), compare);

    UnionFind uf(n);
    T cost = T(0);
    vector<int> edge_id;
    edge_id.reserve(max(0, n - 1));
    for (const auto &e : edges) {
        if (!uf.unite(e.from, e.to)) continue;
        cost += e.cost;
        edge_id.push_back(e.idx);
        if (uf.count() == 1) break;
    }
    if ((int)edge_id.size() != max(0, n - 1)) return {false, T(0), {}};
    return {true, cost, std::move(edge_id)};
}

#endif

/**
 * @brief 最小全域木(Kruskal法)
 */
