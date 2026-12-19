#define STANDALONE

#include <algorithm>
#include <cassert>
#include <climits>
#include <random>
#include <set>
#include <vector>
using namespace std;
using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../geometry/convex/convex_hull.cpp"

vector<IntPoint> brute_hull(vector<IntPoint> points) {
    using Wide = __int128;
    sort(points.begin(), points.end());
    points.erase(unique(points.begin(), points.end()), points.end());
    if (points.size() <= 2) return points;
    auto turn = [](IntPoint a, IntPoint b, IntPoint c) -> Wide {
        return (Wide(b.x) - a.x) * (Wide(c.y) - a.y) -
               (Wide(b.y) - a.y) * (Wide(c.x) - a.x);
    };
    auto distance_squared = [](IntPoint a, IntPoint b) -> Wide {
        Wide x = Wide(b.x) - a.x, y = Wide(b.y) - a.y;
        return x * x + y * y;
    };
    vector<IntPoint> hull;
    IntPoint current = points[0];
    do {
        hull.push_back(current);
        IntPoint next = points[0] == current ? points[1] : points[0];
        for (auto p : points) {
            Wide cross = turn(current, next, p);
            if (cross < 0 || (cross == 0 && distance_squared(current, p) > distance_squared(current, next)))
                next = p;
        }
        current = next;
    } while (current != hull[0]);
    return hull;
}

int brute_contains(const vector<IntPoint> &hull, IntPoint p) {
    if (hull.empty()) return 0;
    if (hull.size() == 1) return hull[0] == p ? 1 : 0;
    bool boundary = false;
    for (size_t i = 0; i < hull.size(); ++i) {
        auto a = hull[i], b = hull[(i + 1) % hull.size()];
        __int128 area = (__int128(b.x) - a.x) * (__int128(p.y) - a.y) -
                        (__int128(b.y) - a.y) * (__int128(p.x) - a.x);
        if (area < 0) return 0;
        if (area == 0 && min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
            min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y)) boundary = true;
    }
    return boundary ? 1 : hull.size() == 2 ? 0 : 2;
}

vector<IntPoint> brute_boundary(vector<IntPoint> points) {
    sort(points.begin(), points.end());
    points.erase(unique(points.begin(), points.end()), points.end());
    if (points.size() <= 2) return points;
    vector<IntPoint> boundary;
    for (auto a : points) {
        for (auto b : points) if (a != b) {
            bool positive = false, negative = false;
            for (auto p : points) {
                __int128 turn = (__int128(b.x) - a.x) * (__int128(p.y) - a.y) -
                                (__int128(b.y) - a.y) * (__int128(p.x) - a.x);
                positive |= turn > 0;
                negative |= turn < 0;
            }
            if (!positive || !negative) {
                boundary.push_back(a);
                break;
            }
        }
    }
    return boundary;
}

void self_check() {
    mt19937 query_rng(282);
    auto check = [&](const vector<IntPoint> &points) {
        const auto original = points;
        const auto hull = convex_hull(points);
        assert(hull == brute_hull(points));
        auto ids = convex_hull_indices(points);
        assert(points == original && ids.size() == hull.size());
        set<int> seen;
        for (size_t i = 0; i < ids.size(); ++i) {
            int id = ids[i];
            assert(0 <= id && id < int(points.size()) && seen.insert(id).second);
            assert(points[id] == hull[i]);
            assert(find(points.begin(), points.end(), hull[i]) - points.begin() == id);
        }
        const auto boundary = convex_hull<true>(points);
        auto sorted_boundary = boundary;
        sort(sorted_boundary.begin(), sorted_boundary.end());
        assert(sorted_boundary == brute_boundary(points));
        auto boundary_ids = convex_hull_indices<true>(points);
        assert(boundary.size() == boundary_ids.size());
        for (size_t i = 0; i < boundary.size(); ++i) {
            assert(points[boundary_ids[i]] == boundary[i]);
            assert(find(points.begin(), points.end(), boundary[i]) - points.begin() == boundary_ids[i]);
        }
        if (hull.size() <= 2) {
            assert(boundary == sorted_boundary);
        } else {
            vector<IntPoint> ordered;
            for (size_t i = 0; i < hull.size(); ++i) {
                auto a = hull[i], b = hull[(i + 1) % hull.size()];
                vector<IntPoint> edge;
                for (auto p : sorted_boundary)
                    if (p != b && brute_contains({a, b}, p) == 1) edge.push_back(p);
                sort(edge.begin(), edge.end(), [&](IntPoint p, IntPoint q) {
                    return a < b ? p < q : q < p;
                });
                ordered.insert(ordered.end(), edge.begin(), edge.end());
            }
            assert(boundary == ordered);
        }
        vector<IntPoint> queries = points;
        for (size_t i = 0; i < hull.size(); ++i) {
            auto a = hull[i], b = hull[(i + 1) % hull.size()];
            queries.emplace_back(ll((__int128(a.x) + b.x) / 2), ll((__int128(a.y) + b.y) / 2));
        }
        for (int i = 0; i < 50; ++i)
            queries.emplace_back(int(query_rng() % 41) - 20, int(query_rng() % 41) - 20);
        for (auto p : queries) assert(contains_convex(hull, p) == brute_contains(hull, p));
    };
    check({});
    check({{0, 0}});
    check({{0, 0}, {0, 0}});
    check({{5, 7}, {5, 7}, {5, 7}, {5, 7}});
    check({{1, 1}, {0, 0}, {1, 0}, {0, 0}});
    check({{0, 0}, {0, 6}, {6, 6}, {6, 0}, {0, 0}, {6, 0}});
    check({{2, 2}, {3, 3}, {0, 0}, {3, 3}, {1, 1}, {0, 0}});
    check({{0, 0}, {6, 0}, {6, 6}, {0, 6}});
    check({{0, 0}, {2, 0}, {0, 2}});
    vector<IntPoint> grid;
    for (int x = -4; x <= 4; ++x)
        for (int y = -4; y <= 4; ++y) grid.emplace_back(x, y);
    check(grid);
    reverse(grid.begin(), grid.end());
    auto duplicates = vector<IntPoint>(grid.begin(), grid.begin() + 20);
    grid.insert(grid.end(), duplicates.begin(), duplicates.end());
    check(grid);
    check({{0, 3}, {0, -1}, {0, 0}, {0, 3}, {0, 1}});
    const vector<IntPoint> square{{0, 0}, {6, 0}, {6, 6}, {0, 6}};
    for (auto p : vector<IntPoint>{{0, 0}, {3, 0}, {0, 3}, {6, 3}, {3, 6}})
        assert(contains_convex(square, p) == 1);
    for (auto p : vector<IntPoint>{{3, 3}, {2, 3}, {3, 2}})
        assert(contains_convex(square, p) == 2);
    for (auto p : vector<IntPoint>{{7, 0}, {0, 7}, {-1, 0}, {0, -1}, {7, 7}})
        assert(contains_convex(square, p) == 0);
    check({{INT_MIN, INT_MAX}, {INT_MAX, INT_MIN}});
    check({{-2000000000, -2000000000}, {2000000000, -2000000000},
           {2000000000, 2000000000}, {-2000000000, 2000000000}});
    check({{INT_MIN, INT_MIN}, {INT_MAX, INT_MIN}, {INT_MAX, INT_MAX}, {INT_MIN, INT_MAX}});
    check({{INT_MIN, INT_MIN}, {0, 0}, {INT_MAX, INT_MAX}, {0, 0}});
    const ll limit = 1000000000000000000LL;
    check({{-limit, -limit}, {limit, -limit}, {limit, limit}, {-limit, limit}});
    check({{-limit, -limit}, {-limit + 1, -limit}, {limit, limit - 1}, {limit, limit}});
    check({{-limit, -limit}, {0, 0}, {limit, limit}, {limit, limit}});
    mt19937 rng(18);
    for (int n : {31, 32, 33, 64, 257, 1024, 4096}) {
        vector<IntPoint> repeated;
        for (int i = 0; i < n; ++i)
            repeated.emplace_back((i & 1) ? limit : -limit, (i & 2) ? limit : -limit);
        check(repeated);
        for (int i = 0; i < n; ++i) {
            ll x = int(rng() % 13) - 6;
            repeated[i] = {x, -31 * x};
        }
        check(repeated);
        for (int mode = 0; mode < 5; ++mode) {
            vector<IntPoint> ps(n);
            for (auto& [x, y] : ps) {
                x = mode == 0 ? 17 : mode == 1 ? rng() % 2 : rng();
                y = rng();
            }
            if (mode == 2) ps.back() = {-limit, limit};
            if (mode == 3) sort(ps.begin(), ps.end());
            if (mode == 4) sort(ps.rbegin(), ps.rend());
            ps.push_back(ps[0]);
            auto expected = brute_hull(ps);
            assert(convex_hull(ps) == expected);
            auto ids = convex_hull_indices(ps);
            assert(ids.size() == expected.size());
            for (size_t i = 0; i < ids.size(); ++i)
                assert(ids[i] == find(ps.begin(), ps.end(), expected[i]) - ps.begin());
        }
    }
    const vector<ll> coords{-limit, -limit + 1, INT_MIN, -2000000000, -1, 0, 1,
                            2000000000, INT_MAX, limit - 1, limit};
    for (int tc = 0; tc < 1000; ++tc) {
        vector<IntPoint> points(rng() % 30);
        for (auto &[x, y] : points) {
            x = tc % 3 == 0 ? int(rng() % 41) - 20 : tc % 3 == 1 ? ll(rng()) + INT_MIN : coords[rng() % coords.size()];
            y = tc % 3 == 0 ? int(rng() % 41) - 20 : tc % 3 == 1 ? ll(rng()) + INT_MIN : coords[rng() % coords.size()];
        }
        check(points);
    }
}

int main() {
    self_check();
}
