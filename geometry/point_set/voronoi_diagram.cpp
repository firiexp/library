#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_VORONOI_DIAGRAM_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_VORONOI_DIAGRAM_CPP

#include "../convex/half_plane_intersection.cpp"
#include "delaunay_triangulation.cpp"

inline vector<Polygon> voronoi_diagram(const vector<IntPoint>& sites, const Polygon& boundary) {
    assert(boundary.size() >= 3);
    auto mesh = delaunay_triangulation(sites, false);
    vector<int> offset(sites.size() + 1);
    for (auto [a, b] : mesh.edges) {
        ++offset[a];
        ++offset[b];
    }
    for (int i = 1; i <= (int)sites.size(); ++i) offset[i] += offset[i - 1];
    vector<int> neighbors(offset.back());
    for (auto [a, b] : mesh.edges) {
        neighbors[--offset[a]] = b;
        neighbors[--offset[b]] = a;
    }

    using internal_half_plane_intersection::HalfPlane;
    Point origin = boundary.front();
    vector<HalfPlane> bounds;
    bounds.reserve(boundary.size());
    int first = min_element(boundary.begin(), boundary.end(), [](Point a, Point b) {
        return a.y != b.y ? a.y > b.y : a.x < b.x;
    }) - boundary.begin();
    for (int i = 0; i < (int)boundary.size(); ++i) {
        Point a = boundary[first] - origin;
        if (++first == (int)boundary.size()) first = 0;
        Point b = boundary[first] - origin;
        if (a.x != b.x || a.y != b.y) bounds.emplace_back(Line(a, b));
    }
    int m = bounds.size();
    assert(m >= 3);
    bool bounds_sorted = is_sorted(bounds.begin(), bounds.end());
    auto support = [&](const HalfPlane& h) {
        auto it = lower_bound(bounds.begin(), bounds.end(), h);
        return it == bounds.end() ? 0 : int(it - bounds.begin());
    };
    auto outside_arc = [&](const HalfPlane& h) -> pair<int, int> {
        auto inside = [&](int k) { return h.side(bounds[k].p) > 0; };
        int low = support(h);
        if (inside(low)) return {0, 0};
        HalfPlane opposite = h;
        opposite.pq *= -1;
        opposite.upper = !opposite.upper;
        int high = support(opposite);
        if (!inside(high)) return {0, m};
        auto endpoint = [&](int l, int r, bool starts_inside) {
            if (l > r) l -= m;
            while (r - l > 1) {
                int k = l + (r - l) / 2;
                if (inside(k < 0 ? k + m : k) == starts_inside) l = k;
                else r = k;
            }
            int k = starts_inside ? r : l;
            return k < 0 ? k + m : k;
        };
        return {endpoint(high, low, true), endpoint(low, high, false)};
    };

    vector<Polygon> cells(sites.size());
    vector<HalfPlane> cuts, merged;
    merged.reserve(m);
    vector<pair<int, int>> skip;
    for (int i = 0; i < (int)sites.size(); ++i) {
        if (mesh.representative[i] != i) continue;
        int degree = offset[i + 1] - offset[i];
        bool reduce = bounds_sorted && m > 4LL * degree;
        cuts.clear();
        skip.clear();
        bool empty = false;
        for (int e = offset[i]; e < offset[i + 1]; ++e) {
            int j = neighbors[e];
            Point mid(0.5 * (sites[i].x + sites[j].x), 0.5 * (sites[i].y + sites[j].y));
            Point d(sites[i].y - sites[j].y, sites[j].x - sites[i].x);
            cuts.emplace_back(mid - origin, d);
            if (!reduce) continue;
            auto [a, b] = outside_arc(cuts.back());
            if (b == m) {
                empty = true;
                break;
            }
            if (a > b) {
                skip.emplace_back(a, m);
                a = 0;
            }
            if (a < b) skip.emplace_back(a, b);
        }
        if (empty) continue;
        sort(skip.begin(), skip.end());
        sort(cuts.begin(), cuts.end());
        merged.clear();
        bool ordered = bounds_sorted;
        auto it = cuts.begin();
        auto append = [&](const HalfPlane& h) {
            while (it != cuts.end() && *it < h) {
                if (!merged.empty() && *it < merged.back()) ordered = false;
                merged.push_back(*it++);
            }
            if (!merged.empty() && h < merged.back()) ordered = false;
            merged.push_back(h);
        };
        int pos = 0;
        for (auto [a, b] : skip) {
            if (b <= pos) continue;
            while (pos < a) append(bounds[pos++]);
            append(HalfPlane(Line(bounds[pos].p, bounds[b == m ? 0 : b].p)));
            pos = b;
        }
        while (pos < m) append(bounds[pos++]);
        if (!merged.empty() && it != cuts.end() && *it < merged.back()) ordered = false;
        merged.insert(merged.end(), it, cuts.end());
        if (!ordered) sort(merged.begin(), merged.end());
        cells[i] = internal_half_plane_intersection::intersect_sorted(merged);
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
