#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/convex/convex_hull.cpp"
#include "../geometry/convex/convex_layers.cpp"

vector<int> repeated_hull(const vector<IntPoint> &points) {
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
    check({{2, 3}, {2, 3}});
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
    for (int trial = 0; trial < 500; ++trial) {
        vector<IntPoint> points;
        int n = rng() % 65;
        for (int i = 0; i < n; ++i)
            points.emplace_back(int(rng() % 17) - 8, int(rng() % 11) - 5);
        check(points);
    }
}
