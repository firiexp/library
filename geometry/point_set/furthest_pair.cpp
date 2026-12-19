#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_FURTHEST_PAIR_CPP

#include "../convex/convex_hull.cpp"

pair<int, int> furthest_pair_convex(const vector<IntPoint> &hull) {
    int n = hull.size();
    if (n < 2) return {-1, -1};
    auto distance_squared = [&](int i, int j) {
        __int128 dx = static_cast<__int128>(hull[i].x) - hull[j].x;
        __int128 dy = static_cast<__int128>(hull[i].y) - hull[j].y;
        return dx * dx + dy * dy;
    };
    pair<int, int> best = {0, 1};
    __int128 best_distance = distance_squared(0, 1);
    auto update = [&](int i, int j) {
        __int128 d = distance_squared(i, j);
        if (d > best_distance) {
            best_distance = d;
            best = {i, j};
        }
    };
    if (n > 2) {
        int j = 1;
        for (int i = 0; i < n; ++i) {
            int next_i = (i + 1) % n;
            auto height = [&](int v) { return cross_i128(hull[i], hull[next_i], hull[v]); };
            while (height((j + 1) % n) > height(j)) j = (j + 1) % n;
            update(i, j);
            update(next_i, j);
            int next_j = (j + 1) % n;
            if (height(next_j) == height(j)) {
                update(i, next_j);
                update(next_i, next_j);
            }
        }
    }
    return best;
}

pair<int, int> furthest_pair(const vector<IntPoint> &points) {
    assert(points.size() >= 2);
    auto hull = convex_hull(points);
    if (hull.size() == 1) return {0, 1};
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
