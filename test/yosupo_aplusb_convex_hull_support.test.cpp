#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/convex/convex_hull_support.cpp"

inline vector<IntPoint> sample_hull(vector<IntPoint> p) {
    sort(p.begin(), p.end());
    p.erase(unique(p.begin(), p.end()), p.end());
    if (p.size() < 3) return p;
    vector<IntPoint> h;
    for (int pass = 0; pass < 2; ++pass) {
        size_t first = h.size();
        for (auto v : p) {
            while (h.size() >= first + 2 && cross_ll(h[h.size() - 2], h.back(), v) <= 0)
                h.pop_back();
            h.push_back(v);
        }
        h.pop_back();
        reverse(p.begin(), p.end());
    }
    return h;
}

inline auto dot(IntPoint p, IntPoint d) {
#if defined(__SIZEOF_INT128__)
    return __int128(p.x) * d.x + __int128(p.y) * d.y;
#else
    return p.x * d.x + p.y * d.y;
#endif
}

inline void check(const vector<IntPoint> &hull, const ConvexHullSupport &support, IntPoint d) {
    auto result = support.max_dot(d);
    if (hull.empty()) {
        assert(result == make_pair(0LL, -1));
        return;
    }
    auto [value, index] = result;
    assert(0 <= index && index < (int)hull.size());
    assert(value == dot(hull[index], d));
    for (auto point : hull) assert(value >= dot(point, d));
}

inline void check_rotations(vector<IntPoint> hull, const vector<IntPoint> &directions) {
    for (int rotation = 0; rotation < max(1, (int)hull.size()); ++rotation) {
        ConvexHullSupport support(hull);
        auto copy = support;
        for (auto d : directions) {
            check(hull, support, d);
            check(hull, copy, d);
        }
        for (int i = 0; i < (int)hull.size(); ++i) {
            auto a = hull[i], b = hull[(i + 1) % hull.size()];
            long long dx = b.x - a.x, dy = b.y - a.y;
            long long scale = gcd(abs(dx), abs(dy));
            if (scale) dx /= scale, dy /= scale;
            if (max(abs(dx), abs(dy)) <= 1000000000LL) {
                check(hull, support, {dy, -dx});
                check(hull, support, {-dy, dx});
            }
        }
        if (!hull.empty()) rotate(hull.begin(), hull.begin() + 1, hull.end());
    }
}

inline void check_extreme() {
    const long long a = INT32_MIN, b = INT32_MAX;
    vector<IntPoint> directions;
    for (auto x : {a, a + 1, -1LL, 0LL, 1LL, b - 1, b})
        for (auto y : {a, a + 1, -1LL, 0LL, 1LL, b - 1, b})
            if (x != a || y != a) directions.push_back({x, y});
    check_rotations({{a, a}, {b, a}, {b, b}, {a, b}}, directions);
    check_rotations({{a, a}, {b, b}}, directions);
    directions.push_back({a, a});
    check_rotations({{a, a + 1}, {b, b - 2}, {b, b}, {a + 1, b}}, directions);
    check_rotations({{b, b}}, directions);
}

inline void check_buckets() {
    mt19937 rng(91211);
    for (int n : {127, 128, 129, 130, 131, 256, 1023, 2048}) {
        for (int scale : {1, 1000, 1000000}) {
            vector<IntPoint> v;
            for (int i = 0; i < n; ++i) {
                long long x = i - n / 2;
                v.push_back({x * scale, x * x});
            }
            for (int t = 0; t < 12; ++t) {
                rotate(v.begin(), v.begin() + rng() % n, v.end());
                ConvexHullSupport support(v);
                for (int k = 0; k < 64; ++k) {
                    auto coord = [&] { return (long long)rng() + INT32_MIN; };
                    check(v, support, {coord(), coord()});
                    int i = rng() % n;
                    auto e = v[(i + 1) % n] - v[i];
                    check(v, support, {e.y, -e.x});
                }
                for (auto& p : v) p = {-p.y, p.x};
            }
        }
    }
}

int main() {
    check_extreme();
    check_buckets();
    vector<IntPoint> directions;
    for (int x = -5; x <= 5; ++x)
        for (int y = -5; y <= 5; ++y) directions.push_back({x, y});
    vector<IntPoint> grid;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y) grid.push_back({x, y});
    for (int mask = 0; mask < (1 << 9); ++mask) {
        vector<IntPoint> points;
        for (int i = 0; i < 9; ++i) if ((mask >> i) & 1) points.push_back(grid[i]);
        check_rotations(sample_hull(points), directions);
    }
    const long long limit = 1000000000LL;
    for (long long x : {-limit, 0LL, limit})
        for (long long y : {-limit, 0LL, limit}) directions.push_back({x, y});
    check_rotations({{-limit, -limit}, {limit, -limit}, {limit, limit}, {-limit, limit}}, directions);
    check_rotations(sample_hull({{-limit, -limit}, {-limit + 1, -limit},
                                 {limit, limit - 1}, {limit, limit}}), directions);
    check_rotations({{-limit, limit}, {limit, -limit}}, directions);
    check_rotations({{limit, -limit}}, directions);
    mt19937_64 rng(437);
    for (int trial = 0; trial < 1500; ++trial) {
        vector<IntPoint> points(rng() % 60);
        for (auto &p : points) {
            long long range = trial % 2 ? limit : 20;
            p.x = (long long)(rng() % (2 * range + 1)) - range;
            p.y = (long long)(rng() % (2 * range + 1)) - range;
        }
        vector<IntPoint> queries{ {0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1}};
        for (int i = 0; i < 20; ++i)
            queries.push_back({(long long)(rng() % (2 * limit + 1)) - limit,
                               (long long)(rng() % (2 * limit + 1)) - limit});
        check_rotations(sample_hull(points), queries);
    }
    vector<IntPoint> parabola;
    for (long long x = -10000; x <= 10000; ++x) parabola.push_back({x, x * x});
    auto hull = sample_hull(parabola);
    ConvexHullSupport support(hull);
    for (int i = 0; i < 1000; ++i) {
        long long x = (long long)(rng() % 20001) - 10000;
        auto result = support.max_dot({2 * x, -1});
        assert(result.second >= 0 && result.first == x * x && hull[result.second] == IntPoint(x, x * x));
    }
    auto owned = ConvexHullSupport(sample_hull(vector<IntPoint>{ {0, 0}, {1, 0}, {0, 1}}));
    assert(owned.max_dot({1, 0}).first == 1);
    const IntPoint direction{-2, 3};
    assert(owned.max_dot(direction).first == 3);
    assert(-owned.max_dot(-direction).first == -2);
}
