#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_SUPPORT_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_SUPPORT_CPP

#include "../basic/int_point.cpp"

class ConvexHullSupport {
    vector<IntPoint> hull;
    vector<int> table;
    static constexpr int step = 4;
    int first = 0, split = 0;
    int bins = 0, mid = 0, sx = 1, sy = 1;

    static bool valid(IntPoint p) {
        return INT32_MIN <= p.x && p.x <= INT32_MAX && INT32_MIN <= p.y && p.y <= INT32_MAX;
    }

    int rotate_index(int i) const {
        int cut = int(hull.size()) - first;
        return i >= cut ? i - cut : first + i;
    }

    int bucket(IntPoint v) const {
        v.x *= sx;
        v.y *= sy;
        bool lower = v.y < 0 || (v.y == 0 && v.x < 0);
        long long q = v.x * bins / (abs(v.x) + abs(v.y));
        return int(lower ? 3 * bins + q : bins - q);
    }

    long long dot(int i, IntPoint d) const {
        long long a = hull[i].x * d.x, b = hull[i].y * d.y;
#ifdef LOCAL
        assert(b <= 0 || a <= LLONG_MAX - b);
#endif
        return a + b;
    }

public:
    explicit ConvexHullSupport(vector<IntPoint> polygon) : hull(std::move(polygon)) {
#ifdef LOCAL
        assert(hull.size() <= size_t(INT_MAX));
        assert(all_of(hull.begin(), hull.end(), valid));
#endif
        int n = int(hull.size());
        if (n <= 2) return;
        auto before = [&](int i, int j) {
            return hull[i].y != hull[j].y ? hull[i].y < hull[j].y : hull[i].x < hull[j].x;
        };
        auto rising = [&](int i) { return before(i, i + 1 == n ? 0 : i + 1); };
        int l = 1, r = n;
        bool up = rising(0);
        while (l < r) {
            int m = l + (r - l) / 2;
            bool less = rising(m) == up ? (up ? before(m, 0) : before(0, m)) : !up;
            if (less) r = m;
            else l = m + 1;
        }
        first = l == n ? 0 : l;
        l = 1;
        r = n;
        while (l < r) {
            int m = l + (r - l) / 2;
            if (rising(rotate_index(m))) l = m + 1;
            else r = m;
        }
        mid = l;
        split = rotate_index(mid);
        if (n < 128) return;
        long long height = hull[split].y - hull[first].y;
        long long width = max_dot({1, 0}).first + max_dot({-1, 0}).first;
        assert(height > 0 && width > 0);
        sx = int(clamp(height / width, 1LL, 32768LL));
        sy = int(clamp(width / height, 1LL, 32768LL));
        bins = min(n / 8, 16384);
        table.resize(4 * bins + 1);
        int j = 0, pos = 0;
        for (; pos <= n - step; pos += step) {
            int i = rotate_index(pos + step - 1);
            int k = bucket(hull[i + 1 == n ? 0 : i + 1] - hull[i]);
            while (j <= k) table[j++] = pos;
        }
        while (j <= 4 * bins) table[j++] = pos;
    }

    pair<long long, int> max_dot(IntPoint direction) const {
#ifdef LOCAL
        assert(valid(direction));
#endif
        int n = int(hull.size());
        if (n == 0) return {0, -1};
        if (direction.x == 0 && direction.y == 0) return {0, 0};
        if (n <= 2) {
            int i = n == 2 && dot(1, direction) > dot(0, direction) ? 1 : 0;
            return {dot(i, direction), i};
        }
        if (!direction.x) {
            int i = direction.y < 0 ? first : split;
            return {dot(i, direction), i};
        }
        int l = direction.x < 0 ? split : first;
        int r = direction.x < 0 ? first : split;
        if (bins) {
            int k = bucket({-direction.y, direction.x});
            l = rotate_index(max(direction.x < 0 ? mid : 0, table[k]));
            r = rotate_index(min(direction.x < 0 ? n : mid, table[k + 1] + step - 1));
        }
        auto positive = [&](int i, int j) {
            IntPoint e = hull[j] - hull[i];
            return e.x * direction.x > e.y * -direction.y;
        };
        if (l > r) {
            if (positive(n - 1, 0)) l = 0;
            else r = n - 1;
        }
        int length = r - l;
        while (length > 0) {
            int half = (length + 1) / 2;
            int m = l + half;
            if (positive(m - 1, m)) l = m;
            length /= 2;
        }
        return {dot(l, direction), l};
    }
};

#endif

/**
 * @brief 凸多角形の指定方向との内積が最大の頂点
 */
