#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/polygon/count_points_in_triangle.cpp"

__int128 signed_area(IntPoint a, IntPoint b, IntPoint c) {
    return (__int128)a.x * (b.y - c.y) + (__int128)b.x * (c.y - a.y) +
           (__int128)c.x * (a.y - b.y);
}

void check(const vector<IntPoint> &a, const vector<IntPoint> &b) {
    CountPointsInTriangle triangles(a, b);
    int n = a.size();
    for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) for (int k = 0; k < n; ++k) {
        int expected = 0;
        for (auto p : b) {
            auto u = signed_area(a[i], a[j], p);
            auto v = signed_area(a[j], a[k], p);
            auto w = signed_area(a[k], a[i], p);
            if ((u > 0 && v > 0 && w > 0) || (u < 0 && v < 0 && w < 0)) ++expected;
        }
        assert(triangles.count(i, j, k) == expected);
    }
}

int main() {
    vector<IntPoint> a{{0, 0}, {0, 4}, {4, 0}, {4, 4}, {2, 2}, {0, 4}, {2, 0}};
    vector<IntPoint> b = a;
    for (int x = -1; x <= 5; ++x) for (int y = -1; y <= 5; ++y) {
        check(a, {{x, y}});
        b.emplace_back(x, y);
    }
    b.insert(b.end(), {{1, 1}, {1, 1}, {0, 2}, {2, 2}, {0, 0}});
    check(a, b);
    check(a, {});
    const long long h = 1000000000000000000LL;
    check({{-h, -h}, {h, h}, {h, h - 1}, {-h, h}, {h, -h}, {0, 0}},
          {{-h, -h}, {0, 0}, {0, 1}, {0, -1}, {h - 1, h - 2}, {h - 1, h - 1}, {h, h}});
    mt19937 rng(575);
    auto point = [&]() -> IntPoint { return {int(rng() % 7) - 3, int(rng() % 7) - 3}; };
    for (int tc = 0; tc < 160; ++tc) {
        vector<IntPoint> vertices(1 + rng() % 9), points(rng() % 25);
        for (auto &p : vertices) p = point();
        for (auto &p : points) p = point();
        check(vertices, points);
    }
}
