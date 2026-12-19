#ifndef FIRIEXP_LIBRARY_GEOMETRY_BASIC_ANY_SEGMENT_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_BASIC_ANY_SEGMENT_INTERSECTION_CPP

#include "segment_intersection.cpp"

pair<int, int> any_segment_intersection(vector<pair<IntPoint, IntPoint>> segments) {
    vector<tuple<long long, bool, int>> events;
    events.reserve(2 * segments.size());
    for (int i = 0; i < (int)segments.size(); ++i) {
        auto &[a, b] = segments[i];
        if (b < a) swap(a, b);
        events.emplace_back(a.x, false, i);
        events.emplace_back(b.x, true, i);
    }
    sort(events.begin(), events.end());

    struct Height {
        long long whole, remainder, denominator;
    };
    long long sweep_x = 0;
    auto height = [&](int i) -> Height {
        const auto &[a, b] = segments[i];
        if (sweep_x <= a.x) return {a.y, 0, 1};
        if (sweep_x >= b.x) return {b.y, 0, 1};
        long long width = b.x - a.x;
        __int128 numerator = (__int128)a.y * (b.x - sweep_x) + (__int128)b.y * (sweep_x - a.x);
        return {(long long)(numerator / width), (long long)(numerator % width), width};
    };
    auto below = [&](int i, int j) {
        Height a = height(i), b = height(j);
        if (a.whole != b.whole) return a.whole < b.whole;
        __int128 left = (__int128)a.remainder * b.denominator;
        __int128 right = (__int128)b.remainder * a.denominator;
        return left != right ? left < right : i < j;
    };
    set<int, decltype(below)> active(below);
    auto intersect = [&](int i, int j) {
        const auto &[a, b] = segments[i];
        const auto &[c, d] = segments[j];
        return segments_intersect(a, b, c, d);
    };
    for (auto [x, ending, i] : events) {
        sweep_x = x;
        if (!ending) {
            auto it = active.insert(i).first;
            if (it != active.begin() && intersect(*prev(it), i)) return {*prev(it), i};
            auto higher = next(it);
            if (higher != active.end() && intersect(i, *higher)) return {i, *higher};
        } else {
            auto it = active.find(i);
            auto higher = next(it);
            if (it != active.begin() && higher != active.end() && intersect(*prev(it), *higher)) {
                return {*prev(it), *higher};
            }
            active.erase(it);
        }
    }
    return {-1, -1};
}

#endif

/**
 * @brief 整数線分の交差ペア探索
 */
