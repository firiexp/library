#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_EUCLIDEAN_MST_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_EUCLIDEAN_MST_CPP

#include "delaunay_triangulation.cpp"
#include "../../datastructure/unionfind/unionfind.cpp"

namespace euclidean_mst_detail {
using Cost = unsigned long long;

inline vector<uint64_t> order(const vector<IntPoint> &points, const vector<pair<int, int>> &edges) {
    int m = edges.size();
    vector<uint64_t> keys(m), buf;
    vector<uint32_t> high(m);
    uint32_t mask = 0;
    for (int i = 0; i < m; ++i) {
        auto [u, v] = edges[i];
        Cost x = abs(points[u].x - points[v].x);
        Cost y = abs(points[u].y - points[v].y);
        Cost d = x * x + y * y;
        keys[i] = (d << 32) | i;
        high[i] = d >> 32;
        mask |= high[i];
    }
    if (m < 1024) {
        if (!mask) sort(keys.begin(), keys.end());
        else sort(keys.begin(), keys.end(), [&](uint64_t a, uint64_t b) {
            uint32_t x = high[uint32_t(a)], y = high[uint32_t(b)];
            return x != y ? x < y : a < b;
        });
    } else {
        packed_radix_detail::sort_by_high_word(keys, buf);
        if (mask) {
            for (auto &k : keys) k = (uint64_t(high[uint32_t(k)]) << 32) | uint32_t(k);
            packed_radix_detail::sort_by_high_word(keys, buf);
        }
    }
    return keys;
}

template<class Index>
inline void merge_edges(vector<pair<int, int>> &tree, const vector<pair<int, int>> &edges, int n, Index index) {
    UnionFind uf(n);
    int used = tree.size();
    tree.resize(n - 1);
    for (int i = 0; i < int(edges.size()); ++i) {
        auto [u, v] = edges[index(i)];
        if (!uf.unite(u, v)) continue;
        tree[used++] = {u, v};
        if (used == n - 1) break;
    }
    assert(used == n - 1);
}

inline vector<pair<int, int>> build(const vector<IntPoint> &points) {
    assert(points.size() <= numeric_limits<int>::max());
    int n = points.size();
    if (n < 2) return {};
    if (n == 2) return {{0, 1}};
    bool fast = delaunay_detail::narrow(points);
    auto mesh = fast ? delaunay_detail::Builder<false>().run(points, false)
                     : delaunay_detail::Builder<true>().run(points, false);
    vector<pair<int, int>> tree;
    tree.reserve(n - 1);
    for (int i = 0; i < n; ++i) {
        int rep = mesh.representative[i];
        if (i != rep) tree.emplace_back(rep, i);
    }
    if (tree.size() + mesh.edges.size() == points.size() - 1) {
        tree.insert(tree.end(), mesh.edges.begin(), mesh.edges.end());
        return tree;
    }
    if (fast) {
        auto keys = order(points, mesh.edges);
        merge_edges(tree, mesh.edges, n, [&](int i) { return uint32_t(keys[i]); });
    } else {
        using namespace delaunay_detail;
        vector<pair<decltype(Scalar::digits), int>> keys;
        keys.reserve(mesh.edges.size());
        for (int i = 0; i < int(mesh.edges.size()); ++i) {
            auto [u, v] = mesh.edges[i];
            auto x = delta(points[u].x, points[v].x);
            auto y = delta(points[u].y, points[v].y);
            keys.emplace_back((x * x + y * y).digits, i);
        }
        sort(keys.begin(), keys.end());
        merge_edges(tree, mesh.edges, n, [&](int i) { return keys[i].second; });
    }
    return tree;
}
}

inline vector<pair<int, int>> euclidean_mst(const vector<IntPoint> &points) {
    return euclidean_mst_detail::build(points);
}

#endif

/**
 * @brief ユークリッド最小全域木
 */
