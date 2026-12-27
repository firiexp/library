#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP

#include "../convex/convex_hull.cpp"

namespace furthest_pair_detail {
inline unsigned __int128 norm2(IntPoint a, IntPoint b) {
    using u128 = unsigned __int128;
    u128 dx = a.x >= b.x ? u128(a.x) - u128(b.x) : u128(b.x) - u128(a.x);
    u128 dy = a.y >= b.y ? u128(a.y) - u128(b.y) : u128(b.y) - u128(a.y);
    return dx * dx + dy * dy;
}

inline __int128 cross_edges(IntPoint a0, IntPoint a1, IntPoint b0, IntPoint b1) {
    __int128 ax = __int128(a1.x) - a0.x;
    __int128 ay = __int128(a1.y) - a0.y;
    __int128 bx = __int128(b1.x) - b0.x;
    __int128 by = __int128(b1.y) - b0.y;
    return ax * by - ay * bx;
}
}

inline pair<int, int> furthest_pair_convex(const vector<IntPoint> &hull) {
    int n = hull.size();
    if (n < 2) return {-1, -1};
    if (n == 2) return {0, 1};
    using furthest_pair_detail::cross_edges;
    using furthest_pair_detail::norm2;

    int opposite = 2, r = n - 1;
    while (opposite < r) {
        int m = opposite + (r - opposite) / 2;
        if (cross_edges(hull[0], hull[1], hull[m], hull[m + 1]) > 0) opposite = m + 1;
        else r = m;
    }

    int i = 0, j = opposite;
    pair<int, int> best = {i, j};
    unsigned __int128 best_distance = norm2(hull[i], hull[j]);
    while (i < opposite || j != 0) {
        int next = j + 1 == n ? 0 : j + 1;
        if (i == opposite) {
            j = next;
        } else if (j == 0) {
            ++i;
        } else {
            auto turn = cross_edges(hull[i], hull[i + 1], hull[j], hull[next]);
            if (turn <= 0) ++i;
            if (turn >= 0) j = next;
        }
        auto d = norm2(hull[i], hull[j]);
        if (d > best_distance) {
            best_distance = d;
            best = {i, j};
        }
    }
    return best;
}

inline pair<int, int> furthest_pair(const vector<IntPoint> &points) {
    assert(points.size() >= 2);
    int n = points.size(), k = 1;
    while (k < n && points[k] == points[0]) ++k;
    if (k == n) return {0, 1};
    auto hull = convex_hull(points);
    auto best = furthest_pair_convex(hull);
    pair<int, int> result = {-1, -1};
    for (int i = 0; i < n; ++i) {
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
