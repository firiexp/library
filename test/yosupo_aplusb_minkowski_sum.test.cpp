#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../geometry/convex/convex_hull.cpp"
#include "../geometry/convex/minkowski_sum.cpp"

#ifdef __SIZEOF_INT128__
using Wide = __int128;
inline constexpr ll test_bound = 1000000000000000000LL;
#else
using Wide = long long;
inline constexpr ll test_bound = 1000000;
#endif

inline vector<IntPoint> brute_hull(vector<IntPoint> points) {
    sort(points.begin(), points.end());
    points.erase(unique(points.begin(), points.end()), points.end());
    if (points.size() <= 2) return points;
    vector<IntPoint> result;
    IntPoint p = points[0];
    do {
        result.push_back(p);
        IntPoint q = p == points[0] ? points[1] : points[0];
        for (IntPoint r : points) {
            Wide x = (Wide)q.x - p.x, y = (Wide)q.y - p.y;
            Wide u = (Wide)r.x - p.x, v = (Wide)r.y - p.y;
            Wide turn = x * v - y * u;
            if (turn < 0 || (turn == 0 && u * u + v * v > x * x + y * y)) q = r;
        }
        p = q;
    } while (p != result[0]);
    return result;
}

inline void check(vector<IntPoint> a, vector<IntPoint> b) {
    auto original_a = a, original_b = b;
    vector<IntPoint> sums;
    for (auto p : a) for (auto q : b) sums.emplace_back(p.x + q.x, p.y + q.y);
    auto expected = brute_hull(sums);
    assert(minkowski_sum(a, b) == expected);
    assert(a == original_a && b == original_b);
    assert(minkowski_sum(b, a) == expected);
}

inline vector<IntPoint> large_polygon(int k, int offset) {
    vector<IntPoint> result;
    ll x = 0, y = 0;
    for (int quadrant = 0; quadrant < 4; ++quadrant) {
        for (int i = 0; i < k; ++i) {
            result.emplace_back(x, y);
            ll dx = 1, dy = 4LL * i + offset;
            for (int j = 0; j < quadrant; ++j) {
                ll old_dx = dx;
                dx = -dy;
                dy = old_dx;
            }
            x += dx;
            y += dy;
        }
    }
    assert(x == 0 && y == 0);
    return result;
}

int main() {
    vector<vector<IntPoint>> hulls;
    for (int mask = 0; mask < 512; ++mask) {
        vector<IntPoint> points;
        for (int i = 0; i < 9; ++i) if (mask >> i & 1) points.emplace_back(i % 3, i / 3);
        hulls.push_back(convex_hull(points));
    }
    for (const auto &a : hulls) for (const auto &b : hulls) check(a, b);
    for (int k : {1, 2, 7, 8, 9, 15}) {
        auto p = large_polygon(k, 1);
        for (int i = 0; i < 4 * k; ++i) {
            check(p, {{1, 2}});
            check(p, {{3, 4}, {3, -1}});
            check(p, {{4, 0}, {1, 1}, {0, 0}});
            rotate(p.begin(), p.begin() + 1, p.end());
        }
    }
    {
        constexpr ll h = 1000000000000000000LL;
        vector<IntPoint> a{{-h, -h}, {h, h - 1}}, b{{h - 1, h - 2}, {-h, -h}};
        vector<IntPoint> expected{{-2 * h, -2 * h}, {-1, -2}, {2 * h - 1, 2 * h - 3}, {0, -1}};
        assert(minkowski_sum(a, b) == expected);
        assert(minkowski_sum(b, a) == expected);
    }
    mt19937_64 rng(137);
    const ll limit = test_bound;
    const vector<ll> coords{-limit, -limit + 1, -1, 0, 1, limit - 1, limit};
    for (int tc = 0; tc < 4000; ++tc) {
        vector<IntPoint> a(rng() % 12), b(rng() % 12);
        for (auto *points : {&a, &b}) {
            for (auto &[x, y] : *points) {
                x = tc % 2 ? coords[rng() % coords.size()] : ll(rng() % 101) - 50;
                y = tc % 2 ? coords[rng() % coords.size()] : ll(rng() % 101) - 50;
            }
            *points = convex_hull(*points);
            if (!points->empty()) rotate(points->begin(), points->begin() + rng() % points->size(), points->end());
        }
        check(a, b);
    }
    auto a = large_polygon(12500, 1), b = large_polygon(12500, 3);
    auto sum = minkowski_sum(a, b);
    assert(sum.size() == a.size() + b.size());
    assert(sum[0] == *min_element(sum.begin(), sum.end()));
    for (int i = 0; i < (int)sum.size(); ++i)
        assert(cross_ll(sum[i], sum[(i + 1) % sum.size()], sum[(i + 2) % sum.size()]) > 0);
}
