#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_HALF_PLANE_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_HALF_PLANE_INTERSECTION_CPP

#include "../basic/geometry.cpp"

namespace internal_half_plane_intersection {

struct HalfPlane {
    Point p, pq;
    bool upper;

    HalfPlane() = default;

    explicit HalfPlane(const Line &l) : p(l.a), pq(l.b - l.a) {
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

Point intersection(const HalfPlane &s, const HalfPlane &t) {
    geometry_real a = cross(t.p - s.p, t.pq) / cross(s.pq, t.pq);
    return s.p + s.pq * a;
}

bool cuts_corner(const HalfPlane &h, const HalfPlane &a, const HalfPlane &b) {
    geometry_real tolerance = EPS * min(fabs(cross(h.pq, a.pq)), fabs(cross(h.pq, b.pq)));
    return h.side(intersection(a, b)) < -tolerance;
}

bool same_point(Point a, Point b) {
    return abs(a - b) < EPS;
}

}  // namespace internal_half_plane_intersection

Polygon half_plane_intersection(vector<Line> ls) {
    using namespace internal_half_plane_intersection;

    vector<HalfPlane> hs;
    hs.reserve(ls.size());
    for (const Line &l : ls) hs.emplace_back(l);

    sort(hs.begin(), hs.end());

    deque<HalfPlane> deq;
    for (size_t i = 0; i < hs.size();) {
        HalfPlane h = hs[i++];
        while (i < hs.size() && h.same_direction(hs[i])) {
            if (hs[i].side(h.p) < 0) h = hs[i];
            ++i;
        }
        while (deq.size() > 1 && cuts_corner(h, deq[deq.size() - 2], deq.back())) {
            deq.pop_back();
        }
        while (deq.size() > 1 && cuts_corner(h, deq[0], deq[1])) {
            deq.pop_front();
            if (cross(h.pq, deq.front().pq) <= 0) return {};
        }
        if (!deq.empty() && cross(deq.back().pq, h.pq) <= 0) return {};
        deq.push_back(h);
    }

    while (deq.size() > 2 && cuts_corner(deq.front(), deq[deq.size() - 2], deq.back())) {
        deq.pop_back();
    }
    while (deq.size() > 2 && cuts_corner(deq.back(), deq[0], deq[1])) {
        deq.pop_front();
    }
    if (deq.size() < 3 || cross(deq.back().pq, deq.front().pq) <= 0) return {};

    Polygon res;
    res.reserve(deq.size());
    for (int i = 0; i < (int)deq.size(); ++i) {
        Point p = intersection(deq[i], deq[(i + 1) % deq.size()]);
        if (res.empty() || !same_point(res.back(), p)) res.push_back(p);
    }
    if (res.size() >= 2 && same_point(res.front(), res.back())) res.pop_back();
    if (res.size() < 3 || fabs(area(res)) < EPS) return {};
    return res;
}

/**
 * @brief 半平面共通部分(Half-Plane Intersection)
 */

#endif
