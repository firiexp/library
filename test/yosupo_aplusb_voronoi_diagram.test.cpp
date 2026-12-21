#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/point_set/voronoi_diagram.cpp"
#include "../geometry/convex/half_plane_intersection.cpp"

using Coordinate = pair<long double, long double>;

vector<Coordinate> all_pair_cell(const vector<IntPoint>& sites, IntPoint p, const Polygon& boundary) {
    vector<Coordinate> cell;
    for (auto q : boundary) cell.emplace_back(q.x, q.y);
    for (auto q : sites) {
        if (q == p || cell.empty()) continue;
        auto side = [&](Coordinate v) {
            auto [x, y] = v;
            return (2 * x - p.x - q.x) * (p.x - q.x) + (2 * y - p.y - q.y) * (p.y - q.y);
        };
        vector<Coordinate> clipped;
        for (int i = 0; i < (int)cell.size(); ++i) {
            auto a = cell[i], b = cell[(i + 1) % cell.size()];
            long double va = side(a), vb = side(b);
            if (va >= 0) clipped.push_back(a);
            if ((va < 0 && vb > 0) || (va > 0 && vb < 0)) {
                long double t = va / (va - vb);
                clipped.emplace_back(a.first + t * (b.first - a.first),
                                     a.second + t * (b.second - a.second));
            }
        }
        cell = move(clipped);
    }
    return cell;
}

long double area2(const vector<Coordinate>& polygon) {
    if (polygon.size() < 3) return 0;
    auto [x0, y0] = polygon.front();
    long double sum = 0;
    for (int i = 1; i + 1 < (int)polygon.size(); ++i) {
        auto [ax, ay] = polygon[i];
        auto [bx, by] = polygon[i + 1];
        sum += (ax - x0) * (by - y0) - (ay - y0) * (bx - x0);
    }
    return sum;
}

vector<Coordinate> corners(const vector<Coordinate>& polygon) {
    vector<Coordinate> distinct, result;
    auto near = [](Coordinate a, Coordinate b) {
        return hypotl(a.first - b.first, a.second - b.second) < 1e-8L;
    };
    for (auto p : polygon) {
        if (distinct.empty() || !near(distinct.back(), p)) distinct.push_back(p);
    }
    if (distinct.size() >= 2 && near(distinct.front(), distinct.back())) distinct.pop_back();
    int n = distinct.size();
    for (int i = 0; i < n; ++i) {
        auto [ax, ay] = distinct[(i + n - 1) % n];
        auto [bx, by] = distinct[i];
        auto [cx, cy] = distinct[(i + 1) % n];
        long double dx = cx - ax, dy = cy - ay;
        if (fabsl((bx - ax) * dy - (by - ay) * dx) > 1e-8L * hypotl(dx, dy)) {
            result.push_back(distinct[i]);
        }
    }
    return result;
}

void check(const vector<IntPoint>& sites, const Polygon& boundary) {
    auto cells = voronoi_diagram(sites, boundary);
    assert(cells.size() == sites.size());
    for (int i = 0; i < (int)sites.size(); ++i) {
        auto expected = all_pair_cell(sites, sites[i], boundary);
        long double expected_area = area2(expected);
        if (expected_area < 2e-10L) {
            assert(cells[i].empty());
            continue;
        }
        vector<Coordinate> got;
        for (auto p : cells[i]) got.emplace_back(p.x, p.y);
        assert(fabsl(area2(got) - expected_area) < 1e-6L * max(1.0L, expected_area));
        auto matches = [](Coordinate p, const vector<Coordinate>& vertices) {
            return any_of(vertices.begin(), vertices.end(), [&](Coordinate q) {
                return hypotl(p.first - q.first, p.second - q.second) < 1e-6L;
            });
        };
        auto got_corners = corners(got), expected_corners = corners(expected);
        assert(got_corners.size() == expected_corners.size());
        for (auto p : got_corners) assert(matches(p, expected_corners));
        for (auto p : expected_corners) assert(matches(p, got_corners));
    }
}

int main() {
    Polygon box{Point(-3, -2), Point(5, -2), Point(5, 4), Point(-3, 4)};
    check({}, box);
    check({{2, 0}}, box);
    check({{0, 0}, {0, 0}, {0, 0}}, box);
    check({{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {1, 1}}, box);
    check({{-6, 0}, {-4, 0}, {-2, 0}, {2, 0}, {2, 0}, {8, 0}}, box);
    check({{-5, 0}, {-1, 0}, {0, -4}, {0, 0}}, box);
    check({{0, 0}, {2, 2}}, {Point(0, 0), Point(2, 0), Point(0, 2)});
    check({{0, 0}, {2, 2}}, {Point(0, 0), Point(1, 1), Point(0, 1)});
    check({{999999998, 999999998}, {999999996, 999999998}},
          {Point(999999995, 999999995), Point(1e9, 999999995), Point(1e9, 1e9), Point(999999995, 1e9)});
    check({{-1000000000, -1000000000}, {1000000000, 1000000000}, {-1000000000, 1000000000}}, box);
    double r = 1e18;
    check({{0, 0}, {1, 0}}, {{r, r}, {r + 4096, r}, {r + 4096, r + 4096}, {r, r + 4096}});
    Polygon sides;
    for (int x = -16; x <= 16; ++x) sides.emplace_back(x, 0);
    for (int x = 16; x >= -16; --x) sides.emplace_back(x, 16);
    sides.push_back(sides.front());
    check({{0, 0}, {0, 32}, {0, -32}, {32, 0}, {-32, 0}, {0, 0}}, sides);
    check({{0, -4}, {4, 0}, {-4, 0}, {0, 4}}, sides);
    Polygon pentagon{Point(-6, -2), Point(1, -3), Point(6, 0), Point(3, 4), Point(-2, 5)};
    mt19937 rng(746);
    for (int t = 0; t < 1200; ++t) {
        vector<IntPoint> sites(rng() % 24);
        for (auto& p : sites) p = {(int)(rng() % 23) - 11, (int)(rng() % 21) - 10};
        check(sites, t % 2 ? box : pentagon);
    }
    for (int m : {7, 8, 9, 15, 16, 17, 23, 24, 25, 64, 129}) {
        Polygon boundary;
        for (int i = 0; i < m; ++i) {
            double angle = 2 * pi * i / m;
            boundary.emplace_back(9 * cos(angle), 6 * sin(angle));
        }
        check({{-7, 0}, {0, 0}, {7, 0}}, boundary);
        check({{0, 0}, {-2, 0}, {2, 0}, {0, -2}, {0, 2}}, boundary);
        for (int t = 0; t < 40; ++t) {
            rotate(boundary.begin(), boundary.begin() + rng() % m, boundary.end());
            vector<IntPoint> sites(rng() % 20);
            for (auto& p : sites) p = {int(rng() % 29) - 14, int(rng() % 31) - 15};
            check(sites, boundary);
        }
    }
    Polygon nearly_collinear{
        Point(0, 0), Point(10, 0), Point(20, 1e-13), Point(30, 0),
        Point(30, 20), Point(0, 20)
    };
    check({{5, 5}, {15, 5}, {25, 5}, {15, 15}}, nearly_collinear);
}
