#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP

#include "../convex/convex_hull.cpp"

namespace furthest_pair_detail {
__int128 norm2(IntPoint p) {
    return __int128(p.x) * p.x + __int128(p.y) * p.y;
}

vector<IntPoint> build_hull(const vector<IntPoint> &points) {
    if (points.size() < 65536) return convex_hull(points);
    IntPoint sw = points[0], ne = sw, se = sw, nw = sw;
    size_t samples = min<size_t>(1024, points.size() / 256);
    size_t stride = points.size() / samples;
    for (size_t i = 1; i < samples; ++i) {
        auto p = points[i * stride];
        if (p.x + p.y < sw.x + sw.y) sw = p;
        if (p.x + p.y > ne.x + ne.y) ne = p;
        if (p.x - p.y < nw.x - nw.y) nw = p;
        if (p.x - p.y > se.x - se.y) se = p;
    }
    auto l = max(sw.x, nw.x), r = min(se.x, ne.x);
    auto b = max(sw.y, se.y), t = min(nw.y, ne.y);
    if (l > r || b > t) return convex_hull(points);
    auto inside = [&](IntPoint p) {
        return (l <= p.x) & (p.x <= r) & (b <= p.y) & (p.y <= t);
    };
    size_t hits = 0;
    for (size_t i = 0; i < samples; ++i) hits += inside(points[i * stride + 1]);
    if (4 * hits < 3 * samples) return convex_hull(points);
    vector<IntPoint> outside;
    outside.reserve(points.size() + 4);
    outside.insert(outside.end(), {sw, se, ne, nw});
    for (auto p : points) if (!inside(p)) outside.push_back(p);
    return convex_hull(move(outside));
}
}

pair<int, int> furthest_pair_convex(const vector<IntPoint> &hull) {
    int n = hull.size();
    if (n < 2) return {-1, -1};
    if (n == 2) return {0, 1};
    auto cross = [](IntPoint a, IntPoint b) {
        return __int128(a.x) * b.y - __int128(a.y) * b.x;
    };
    using furthest_pair_detail::norm2;

    IntPoint first = hull[1] - hull[0];
    int opposite = 2, r = n - 1;
    while (opposite < r) {
        int m = opposite + (r - opposite) / 2;
        if (cross(first, hull[m + 1] - hull[m]) > 0) opposite = m + 1;
        else r = m;
    }

    int i = 0, j = opposite;
    pair<int, int> best = {i, j};
    __int128 best_distance = norm2(hull[i] - hull[j]);
    while (i < opposite || j != 0) {
        int next = j + 1 == n ? 0 : j + 1;
        if (i == opposite) {
            j = next;
        } else if (j == 0) {
            ++i;
        } else {
            auto turn = cross(hull[i + 1] - hull[i], hull[next] - hull[j]);
            if (turn <= 0) ++i;
            if (turn >= 0) j = next;
        }
        auto d = norm2(hull[i] - hull[j]);
        if (d > best_distance) {
            best_distance = d;
            best = {i, j};
        }
    }
    return best;
}

pair<int, int> furthest_pair(const vector<IntPoint> &points) {
    assert(points.size() >= 2);
    int n = points.size(), k = 1;
    while (k < n && points[k] == points[0]) ++k;
    if (k == n) return {0, 1};
    if (points.size() <= 10) {
        pair<int, int> best = {0, 1};
        __int128 longest = 0;
        for (int i = 1; i < int(points.size()); ++i) {
            for (int j = 0; j < i; ++j) {
                auto d = furthest_pair_detail::norm2(points[i] - points[j]);
                if (d > longest) {
                    longest = d;
                    best = {j, i};
                }
            }
        }
        return best;
    }
    int m = k + 1;
    while (m < n && cross_i128(points[0], points[k], points[m]) == 0) ++m;
    vector<IntPoint> hull;
    if (m == n || m >= max(32, n / 8)) {
        auto [l, r] = minmax_element(points.begin(), points.begin() + m);
        if (m == n) return {int(l - points.begin()), int(r - points.begin())};
        vector<IntPoint> rest(points.begin() + m - 2, points.end());
        rest[0] = *l;
        rest[1] = *r;
        hull = convex_hull(move(rest));
    } else {
        hull = furthest_pair_detail::build_hull(points);
    }
    auto best = furthest_pair_convex(hull);
    pair<int, int> result = {-1, -1};
    for (int i = 0; i < int(points.size()); ++i) {
        if (points[i] == hull[best.first]) result.first = i;
        if (points[i] == hull[best.second]) result.second = i;
        if (result.first != -1 && result.second != -1) break;
    }
    return result;
}

#endif

/**
 * @brief 最遠点対
 */
