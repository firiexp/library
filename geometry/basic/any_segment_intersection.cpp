#ifndef FIRIEXP_LIBRARY_GEOMETRY_BASIC_ANY_SEGMENT_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_BASIC_ANY_SEGMENT_INTERSECTION_CPP

#include "segment_intersection.cpp"
#include "../../util/internal/packed_radix.cpp"

inline pair<int, int> any_segment_intersection(vector<pair<IntPoint, IntPoint>> segments) {
    assert(segments.size() <= size_t(numeric_limits<int>::max()));
    int n = segments.size();
    if (n < 2) return {-1, -1};
    auto intersect = [&](int i, int j) {
        const auto &[a, b] = segments[i];
        const auto &[c, d] = segments[j];
        return segments_intersect(a, b, c, d);
    };
    for (int i = 0; i < n; ++i) {
        auto &[a, b] = segments[i];
        if (b < a) swap(a, b);
        if (i && intersect(i - 1, i)) return {i - 1, i};
    }
    auto order = [&](auto endpoint) {
        vector<int> ids(n);
        iota(ids.begin(), ids.end(), 0);
        auto axis = &IntPoint::x;
        auto coordinate = [&](int i) { return (segments[i].*endpoint).*axis; };
        auto same_x = [&](int i) { return coordinate(i) == coordinate(0); };
        if (all_of(ids.begin(), ids.end(), same_x)) axis = &IntPoint::y;
        auto less = [&](int i, int j) { return coordinate(i) < coordinate(j); };
        if (is_sorted(ids.begin(), ids.end(), less)) return ids;
        if (n < 512) {
            sort(ids.begin(), ids.end(), less);
            return ids;
        }
        vector<uint64_t> keys(n), buffer;
        buffer.reserve(n);
        long long lo = coordinate(0), hi = coordinate(0);
        for (int i = 1; i < n; ++i) {
            lo = min(lo, coordinate(i));
            hi = max(hi, coordinate(i));
        }
        auto offset = [&](int i) { return uint64_t(coordinate(i)) - uint64_t(lo); };
        for (int i = 0; i < n; ++i) keys[i] = (uint64_t(uint32_t(offset(i))) << 32) | uint32_t(i);
        packed_radix_detail::sort_by_high_word(keys, buffer);
        if (uint64_t(hi) - uint64_t(lo) > UINT32_MAX) {
            for (auto &key : keys) {
                int i = uint32_t(key);
                key = (offset(i) & ~uint64_t(UINT32_MAX)) | uint32_t(i);
            }
            packed_radix_detail::sort_by_high_word(keys, buffer);
        }
        for (int i = 0; i < n; ++i) ids[i] = uint32_t(keys[i]);
        return ids;
    };
    using Segment = pair<IntPoint, IntPoint>;
    auto starts = order(&Segment::first), ends = order(&Segment::second);
    auto below = [&](int i, int j) {
        const auto &[a, b] = segments[i];
        const auto &[c, d] = segments[j];
        if (a.x == c.x) return a.y == c.y ? i < j : a.y < c.y;
        auto side = a.x < c.x ? cross_i128(a, b, c) : -cross_i128(c, d, a);
        return side == 0 ? i < j : side > 0;
    };
    set<int, decltype(below)> active(below);
    using Iterator = decltype(active.begin());
    constexpr bool store_positions = is_trivially_copyable_v<Iterator>;
    vector<Iterator> position(store_positions ? n : 0);
    int l = 0, r = 0;
    while (r < n) {
        if (l < n && segments[starts[l]].first.x <= segments[ends[r]].second.x) {
            int i = starts[l++];
            auto it = active.insert(active.end(), i);
            if constexpr (store_positions) position[i] = it;
            if (it != active.begin() && intersect(*prev(it), i)) return {*prev(it), i};
            auto higher = next(it);
            if (higher != active.end() && intersect(i, *higher)) return {i, *higher};
        } else {
            int i = ends[r++];
            auto it = store_positions ? position[i] : active.find(i);
            assert(it != active.end());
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
