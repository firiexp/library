#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_EUCLIDEAN_MST_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_EUCLIDEAN_MST_CPP

#include "delaunay_triangulation.cpp"
#include "../../graph/spanning_tree/kruskal.cpp"

inline vector<pair<int, int>> euclidean_mst(const vector<IntPoint> &points) {
    auto mesh = delaunay_triangulation(points, false);
    for (int i = 0; i < (int)points.size(); ++i) {
        int rep = mesh.representative[i];
        if (i != rep) mesh.edges.emplace_back(rep, i);
    }
    vector<KruskalEdge<__int128>> candidates;
    candidates.reserve(mesh.edges.size());
    for (auto [u, v] : mesh.edges) {
        auto d = points[u] - points[v];
        candidates.emplace_back(u, v, d.x * d.x + d.y * d.y);
    }
    auto mst = kruskal((int)points.size(), move(candidates));
    vector<pair<int, int>> tree;
    tree.reserve(mst.edge_id.size());
    for (int i : mst.edge_id) tree.push_back(mesh.edges[i]);
    return tree;
}

#endif

/**
 * @brief ユークリッド最小全域木
 */
