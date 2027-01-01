#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/convex/convex_hull.cpp"
#include "../geometry/convex/convex_layers.cpp"

inline vector<int> repeated_hull(const vector<IntPoint> &points) {
    vector<int> result(points.size());
    vector<IntPoint> remaining = points;
    for (int depth = 1; !remaining.empty(); ++depth) {
        auto hull = convex_hull<true>(remaining);
        set<IntPoint> boundary(hull.begin(), hull.end());
        remaining.clear();
        for (int i = 0; i < int(points.size()); ++i) {
            if (result[i]) continue;
            if (boundary.count(points[i])) result[i] = depth;
            else remaining.push_back(points[i]);
        }
    }
    return result;
}

int main() {
    mt19937 rng(576);
    auto check = [&](vector<IntPoint> points) {
        for (int rep = 0; rep < 3; ++rep) {
            assert(convex_layers(points) == repeated_hull(points));
            shuffle(points.begin(), points.end(), rng);
        }
    };
    check({});
    check({{2, 3}});
    check({{2, 3}, {2, 3}});
    check({{0, 0}, {1, -1}, {2, -1}, {3, 0}, {4, 0}, {5, -5}, {6, 1}, {7, 3}});
    check({{0, 3}, {1, 2}, {2, 0}, {3, 2}, {4, 0}, {5, 4}, {6, -5}, {7, 2}, {8, 5}});
    for (int mask = 0; mask < (1 << 9); ++mask) {
        vector<IntPoint> points;
        for (int i = 0; i < 9; ++i) {
            if (mask >> i & 1) points.emplace_back(i % 3, i / 3);
        }
        check(points);
    }
    vector<IntPoint> rings;
    for (int r = 1; r <= 24; ++r) {
        for (int x : {-r, r}) {
            for (int y : {-r, 0, r}) rings.emplace_back(x, y);
        }
        rings.emplace_back(0, r);
        rings.emplace_back(0, -r);
    }
    rings.emplace_back(0, 0);
    check(rings);
    const long long m = 1000000000000000000LL;
    check({{-m, -m}, {-m, m}, {m, m}, {m, -m}, {0, -m}, {1, 1}, {0, 0}, {-1, -1}, {1, 1}});
    for (long long w : {2147483646LL, 2147483647LL, 2147483648LL, 2 * m}) {
        long long a = -m + w;
        check({{-m, -m}, {a, -m}, {a, a}, {-m, a}, {a - 1, a - 1}, {a - 1, -m + 2}, {-m + 1, a - 2}});
        vector<IntPoint> cloud;
        for (int i = 0; i < 128; ++i) {
            long long x = -m + (w / 128) * i;
            cloud.emplace_back(x, x + int(rng() % 3));
        }
        check(cloud);
    }
    for (int n : {7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, 256, 257}) {
        vector<IntPoint> arc, segment, near_line;
        for (int i = 0; i < n; ++i) {
            long long x = (i - n / 2) * (m / (n / 2));
            arc.emplace_back(x, -i * i);
            segment.emplace_back(m, x);
            near_line.emplace_back(x, x / 2 + i % 3);
        }
        arc.emplace_back(-m, m);
        arc.emplace_back(m, m);
        check(arc);
        check(segment);
        check(near_line);
    }
    for (int n : {255, 256, 257, 2048}) {
        vector<IntPoint> grid;
        for (int i = 0; i < n; ++i) grid.emplace_back(i % 4, i / 4);
        grid.emplace_back(m, 0);
        sort(grid.begin(), grid.end());
        check(grid);
    }
    for (int trial = 0; trial < 500; ++trial) {
        vector<IntPoint> points;
        int n = rng() % 65;
        for (int i = 0; i < n; ++i)
            points.emplace_back(int(rng() % 17) - 8, int(rng() % 11) - 5);
        check(points);
    }
}
