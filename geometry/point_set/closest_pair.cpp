#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_CLOSEST_PAIR_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_CLOSEST_PAIR_CPP

#include "../basic/int_point.cpp"

namespace closest_pair_detail {
inline long long square_difference(int a, int b) {
    long long d = (long long)a - b;
    return d * d;
}

inline __uint128_t square_difference(long long a, long long b) {
    uint64_t d = a < b ? uint64_t(b) - uint64_t(a) : uint64_t(a) - uint64_t(b);
    return __uint128_t(d) * d;
}

inline long long sum_squares(long long x, long long y) {
    return x + y;
}

inline pair<bool, __uint128_t> sum_squares(__uint128_t x, __uint128_t y) {
    __uint128_t low = x + y;
    return {low < x, low};
}

template<class Point, class Less>
void sort_buckets(Point *a, Point *buf, int len, Less less) {
    if (len < 128) {
        sort(a, a + len, less);
        return;
    }
    auto axis = &Point::x;
    int lo = a[0].x, hi = lo;
    for (int i = 1; i < len; ++i) {
        lo = min(lo, int(a[i].x));
        hi = max(hi, int(a[i].x));
    }
    if (lo == hi) {
        axis = &Point::y;
        lo = hi = a[0].y;
        for (int i = 1; i < len; ++i) {
            lo = min(lo, int(a[i].y));
            hi = max(hi, int(a[i].y));
        }
    }
    if (lo == hi) return;
    int shift = 0;
    while (((hi - lo) >> shift) >= min(len / 6, 65536)) ++shift;
    auto bucket = [&](const Point &p) { return (p.*axis - lo) >> shift; };
    vector<int> start(((hi - lo) >> shift) + 2);
    for (int i = 0; i < len; ++i) ++start[bucket(a[i])];
    for (int i = 1; i < int(start.size()); ++i) start[i] += start[i - 1];
    for (int i = 0; i < len; ++i) buf[--start[bucket(a[i])]] = a[i];
    for (int i = 1; i < int(start.size()); ++i) {
        int l = start[i - 1], k = start[i] - l;
        if (k > 1) sort_buckets(buf + l, a + l, k, less);
    }
    copy_n(buf, len, a);
}

template<class Coord>
pair<int, int> solve(const vector<IntPoint> &points, IntPoint origin, int width = 0, int height = 0) {
    struct Point {
        Coord x, y;
        int index;
    };
    int n = points.size();
    vector<Point> ps;
    ps.reserve(n);
    bool transpose = width < height;
    if (transpose) swap(width, height);
    for (int i = 0; i < n; ++i) {
        Point p{Coord(points[i].x - origin.x), Coord(points[i].y - origin.y), i};
        if (transpose) swap(p.x, p.y);
        ps.push_back(p);
    }
    auto less = [](const Point &a, const Point &b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    };
    if (n < 128 || !is_same_v<Coord, int>) {
        sort(ps.begin(), ps.end(), less);
    } else if (is_sorted(ps.rbegin(), ps.rend(), less)) {
        reverse(ps.begin(), ps.end());
    } else if (!is_sorted(ps.begin(), ps.end(), less)) {
        vector<Point> tmp(n);
        sort_buckets(ps.data(), tmp.data(), n, less);
    }
    for (int i = 1; i < n; ++i) {
        if (ps[i - 1].x == ps[i].x && ps[i - 1].y == ps[i].y) {
            return {ps[i - 1].index, ps[i].index};
        }
    }

    auto distance = [](const Point &a, const Point &b) {
        return sum_squares(square_difference(a.x, b.x), square_difference(a.y, b.y));
    };
    auto best = distance(ps[0], ps[1]);
    pair<int, int> answer{ps[0].index, ps[1].index};
    auto update = [&](const Point &a, const Point &b) {
        auto d = distance(a, b);
        if (d < best) {
            best = d;
            answer = {a.index, b.index};
        }
    };

    auto by_y = [](const Point &a, const Point &b) { return a.y < b.y; };
    if (is_sorted(ps.begin(), ps.end(), by_y) || is_sorted(ps.rbegin(), ps.rend(), by_y)) {
        for (int i = 2; i < n; ++i) update(ps[i - 1], ps[i]);
        return answer;
    }

    if constexpr (is_same_v<Coord, int>) {
        for (int i = 2; i < n; ++i) update(ps[i - 1], ps[i]);
        if (best == 1) return answer;
        int shift = 1;
        while (shift < 31 && (1ULL << (2 * shift)) < uint64_t(best)) ++shift;
        unsigned rows = 4;
        while (rows < unsigned(n) && rows <= unsigned(height >> shift)) rows <<= 1;
        vector<int> head(rows, -1), next(n);
        long long budget = 8LL * n;
        for (int i = 0; i < n && budget; ++i) {
            int row = (ps[i].y >> shift) + 1;
            for (int k = row - 1; k <= row + 1 && budget; ++k) {
                for (int j = head[k & (rows - 1)]; j != -1; j = next[j]) {
                    if (square_difference(ps[i].x, ps[j].x) >= best) break;
                    update(ps[i], ps[j]);
                    if (!--budget) break;
                }
            }
            next[i] = head[row & (rows - 1)];
            head[row & (rows - 1)] = i;
        }
        if (budget) return answer;
    }

    vector<Point> scratch(n);
    auto dfs = [&](auto &&self, int l, int r) -> void {
        if (r - l <= 8) {
            for (int i = l; i < r; ++i) {
                for (int j = i + 1; j < r; ++j) update(ps[i], ps[j]);
            }
            sort(ps.begin() + l, ps.begin() + r, by_y);
            return;
        }
        int m = l + (r - l) / 2;
        Coord mid_x = ps[m].x;
        self(self, l, m);
        self(self, m, r);
        merge(ps.begin() + l, ps.begin() + m, ps.begin() + m, ps.begin() + r, scratch.begin(), by_y);
        copy_n(scratch.begin(), r - l, ps.begin() + l);
        int count = 0;
        for (int i = l; i < r; ++i) {
            if (sum_squares(square_difference(ps[i].x, mid_x), 0) >= best) continue;
            for (int j = count - 1; j >= 0; --j) {
                if (sum_squares(square_difference(ps[i].y, scratch[j].y), 0) >= best) break;
                update(ps[i], scratch[j]);
            }
            scratch[count++] = ps[i];
        }
    };
    dfs(dfs, 0, n);
    return answer;
}
}

inline pair<int, int> closest_pair(const vector<IntPoint> &points) {
    assert(points.size() >= 2);
    if (points.size() == 2) return {0, 1};
    IntPoint lo = points[0], hi = points[0];
    for (const auto &p : points) {
        lo.x = min(lo.x, p.x);
        lo.y = min(lo.y, p.y);
        hi.x = max(hi.x, p.x);
        hi.y = max(hi.y, p.y);
    }
    if (__int128_t(hi.x) - lo.x <= INT32_MAX && __int128_t(hi.y) - lo.y <= INT32_MAX) {
        if (points.size() <= 24) {
            long long best = numeric_limits<long long>::max();
            pair<int, int> answer;
            for (int i = 1; i < int(points.size()); ++i) {
                for (int j = 0; j < i; ++j) {
                    long long dx = points[i].x - points[j].x;
                    long long dy = points[i].y - points[j].y;
                    long long d = dx * dx + dy * dy;
                    if (d < best) {
                        best = d;
                        answer = {j, i};
                        if (!d) return answer;
                    }
                }
            }
            return answer;
        }
        return closest_pair_detail::solve<int>(points, lo, int(hi.x - lo.x), int(hi.y - lo.y));
    }
    return closest_pair_detail::solve<long long>(points, {0, 0});
}

#endif

/**
 * @brief Closest Pair
 */
