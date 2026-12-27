#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_HALF_PLANE_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_HALF_PLANE_INTERSECTION_CPP

#include "../internal/real_plane.cpp"

namespace internal_half_plane_intersection {

struct HalfPlane {
    Point p, pq;
    bool upper;

    HalfPlane() = default;

    explicit HalfPlane(const Line &l) : HalfPlane(l.a, l.b - l.a) {}

    HalfPlane(Point origin, Point direction) : p(origin), pq(direction) {
        pq /= max(fabs(pq.x), fabs(pq.y));
        upper = pq.y > 0 || (pq.y == 0 && pq.x < 0);
    }

    bool operator<(const HalfPlane &other) const {
        if (upper != other.upper) return upper < other.upper;
        return cross(pq, other.pq) > 0;
    }

    geometry_real side(Point r) const {
        return cross(pq, r - p);
    }

    bool same_direction(const HalfPlane &other) const {
        if (upper != other.upper) return false;
        geometry_real a = pq.x * other.pq.y, b = pq.y * other.pq.x;
        return fabs(a - b) <= numeric_limits<geometry_real>::epsilon() * (fabs(a) + fabs(b));
    }
};

inline Point intersection(const HalfPlane &s, const HalfPlane &t) {
    geometry_real a = cross(t.p - s.p, t.pq) / cross(s.pq, t.pq);
    return s.p + s.pq * a;
}

inline bool cuts_corner(const HalfPlane &h, const HalfPlane &a, const HalfPlane &b) {
    geometry_real tolerance = EPS * min(fabs(cross(h.pq, a.pq)), fabs(cross(h.pq, b.pq)));
    return h.side(intersection(a, b)) < -tolerance;
}

inline bool same_point(Point a, Point b) {
    return abs(a - b) < EPS;
}

inline Polygon intersect_sorted(vector<HalfPlane>& hs) {
    size_t l = 0, r = 0;
    for (size_t i = 0; i < hs.size();) {
        HalfPlane h = hs[i++];
        while (i < hs.size() && h.same_direction(hs[i])) {
            if (hs[i].side(h.p) < 0) h = hs[i];
            ++i;
        }
        while (r - l > 1 && cuts_corner(h, hs[r - 2], hs[r - 1])) --r;
        while (r - l > 1 && cuts_corner(h, hs[l], hs[l + 1])) {
            ++l;
            if (cross(h.pq, hs[l].pq) <= 0) return {};
        }
        if (l < r && cross(hs[r - 1].pq, h.pq) <= 0) return {};
        hs[r++] = h;
    }

    while (r - l > 2 && cuts_corner(hs[l], hs[r - 2], hs[r - 1])) --r;
    while (r - l > 2 && cuts_corner(hs[r - 1], hs[l], hs[l + 1])) ++l;
    if (r - l < 3 || cross(hs[r - 1].pq, hs[l].pq) <= 0) return {};

    Polygon res;
    res.reserve(r - l);
    for (size_t i = l; i < r; ++i) {
        Point p = intersection(hs[i], hs[i + 1 == r ? l : i + 1]);
        if (res.empty() || !same_point(res.back(), p)) res.push_back(p);
    }
    if (res.size() >= 2 && same_point(res.front(), res.back())) res.pop_back();
    if (res.size() < 3 || fabs(area(res)) < EPS) return {};
    return res;
}

}

inline Polygon half_plane_intersection(vector<Line> ls) {
    using namespace internal_half_plane_intersection;

    vector<HalfPlane> hs;
    hs.reserve(ls.size());
    for (const Line &l : ls) hs.emplace_back(l);

    sort(hs.begin(), hs.end());
    return intersect_sorted(hs);
}

/**
 * @brief 半平面共通部分(Half-Plane Intersection)
 */

#endif
