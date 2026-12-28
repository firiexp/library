#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/point_set/rectangle_union_beats.cpp"
#include "../geometry/point_set/area_of_union_of_rectangles.cpp"

using Rect = array<int, 4>;

inline void check(const vector<Rect>& rects) {
    RectangleUnionBeats beats;
    AreaOfUnionOfRectangles<int, uint64_t> sweep;
    for (auto [l, d, r, u] : rects) {
        beats.add_rectangle(l, d, r, u);
        sweep.add_rectangle(l, d, r, u);
    }
    uint64_t expected = sweep.solve();
    assert(beats.solve() == expected);
    assert(beats.solve() == expected);
}

int main() {
    check({});
    check({{0, 0, 0, 1}, {1, 0, -1, 2}, {1, 2, 3, 2}});
    check({{0, 0, 3, 2}, {1, 1, 4, 3}, {3, 1, 4, 2}});
    check({{INT_MIN, INT_MIN, INT_MAX, INT_MAX}, {-2, -1, 0, 0}, {1, 1, 2, 2}});
    check({{INT_MIN, INT_MIN, 0, 0}, {-1, -1, INT_MAX, INT_MAX}, {-2, -9, 1, 1}});
    RectangleUnionBeats full;
    full.add_rectangle(INT_MIN, INT_MIN, INT_MAX, INT_MAX);
    uint64_t side = UINT32_MAX;
    assert(full.solve() == side * side);
    full.add_rectangle(0, 0, 1, 1);
    assert(full.solve() == side * side);

    mt19937 rng(105305);
    for (int it = 0; it < 3000; ++it) {
        RectangleUnionBeats solver;
        bool used[16][16] = {};
        int n = rng() % 50;
        uint64_t area = 0;
        for (int j = 0; j < n; ++j) {
            int l = rng() % 17, d = rng() % 17, r = rng() % 17, u = rng() % 17;
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            solver.add_rectangle(l - 8, d - 8, r - 8, u - 8);
            for (int x = l; x < r; ++x) {
                for (int y = d; y < u; ++y) {
                    area += !used[x][y];
                    used[x][y] = true;
                }
            }
        }
        assert(solver.solve() == area);
    }

    for (int n : {511, 512, 513, 1023, 1024, 1025, 3000, 10000}) {
        vector<Rect> rects;
        for (int i = 0; i < n; ++i) {
            int l = rng(), r = rng(), d = rng(), u = rng();
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            rects.push_back({l, d, r, u});
        }
        check(rects);
        for (int i = 0; i < n; ++i) rects[i] = {i, i, i + n, i + n};
        check(rects);
        for (int i = 1; i < n; i += 8) swap(rects[i - 1][2], rects[i][2]);
        check(rects);
        for (int i = 0; i < n; ++i) rects[i] = {i, -i, i + 3, i + 1};
        check(rects);
        reverse(rects.begin(), rects.end());
        check(rects);
        for (auto& p : rects) {
            swap(p[0], p[1]);
            swap(p[2], p[3]);
        }
        check(rects);
    }
    vector<Rect> nested;
    for (int i = 0; i < 4096; ++i) {
        nested.push_back({INT_MIN + i, INT_MIN + i, INT_MAX - i, INT_MAX - i});
    }
    check(nested);
    vector<Rect> strips;
    for (int i = 0; i < 4096; ++i) {
        strips.push_back({INT_MIN, 2 * i, INT_MAX, 2 * i + 1});
        strips.push_back({2 * i, INT_MIN, 2 * i + 1, INT_MAX});
    }
    check(strips);
    RectangleUnionBeats cross;
    for (auto [l, d, r, u] : strips) cross.add_rectangle(l, d, r, u);
    uint64_t area = cross.solve();
    assert(area == 8192 * side - 4096 * 4096);
    for (int width : {7, 8, 9, 15, 16, 17, 255, 256, 257}) {
        vector<Rect> ranges;
        for (int i = 0; i < 4000; ++i) {
            int x = int(rng() % 300000) - 80000;
            ranges.push_back({x, i, x + 20000, i + width});
        }
        check(ranges);
    }
}
