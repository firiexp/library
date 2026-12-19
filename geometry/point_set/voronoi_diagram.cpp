#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_VORONOI_DIAGRAM_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_VORONOI_DIAGRAM_CPP

#include "../convex/half_plane_intersection.cpp"
#include "delaunay_triangulation.cpp"

vector<Polygon> voronoi_diagram(const vector<IntPoint>& sites, const Polygon& boundary) {
    assert(boundary.size() >= 3);
    auto mesh = delaunay_triangulation(sites);
    vector<vector<int>> neighbors(sites.size());
    for (auto [a, b] : mesh.edges) {
        neighbors[a].push_back(b);
        neighbors[b].push_back(a);
    }

    Point origin = boundary.front();
    vector<Line> bounds;
    bounds.reserve(boundary.size());
    for (int i = 0; i < (int)boundary.size(); ++i) {
        bounds.emplace_back(boundary[i] - origin, boundary[(i + 1) % boundary.size()] - origin);
    }

    vector<Polygon> cells(sites.size());
    for (int i = 0; i < (int)sites.size(); ++i) {
        if (mesh.representative[i] != i) continue;
        vector<Line> lines;
        lines.reserve(bounds.size() + neighbors[i].size());
        lines.insert(lines.end(), bounds.begin(), bounds.end());
        for (int j : neighbors[i]) {
            Point mid(0.5 * (sites[i].x + sites[j].x), 0.5 * (sites[i].y + sites[j].y));
            Point direction(sites[i].y - sites[j].y, sites[j].x - sites[i].x);
            lines.emplace_back(mid - origin, mid + direction - origin);
        }
        cells[i] = half_plane_intersection(std::move(lines));
        for (auto& p : cells[i]) p += origin;
    }
    for (int i = 0; i < (int)sites.size(); ++i) {
        if (mesh.representative[i] != i) cells[i] = cells[mesh.representative[i]];
    }
    return cells;
}

#endif

/**
 * @brief 凸多角形で切り取るボロノイ図
 */
