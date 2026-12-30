#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/range_query_2d/static_rectangle_sum.cpp"

template<class Coord>
inline void check(const StaticRectangleSum<long long, Coord>& solver) {
    auto points = solver.points;
    auto queries = solver.queries;
    vector<long long> expected(queries.size());
    for (int i = 0; i < (int)queries.size(); ++i) {
        auto [l, d, r, u] = queries[i];
        for (auto p : points) {
            if (l <= p.x && p.x < r && d <= p.y && p.y < u) expected[i] += p.w;
        }
    }
    for (int repeat = 0; repeat < 3; ++repeat) {
        assert(solver.solve() == expected);
        assert(solver.points.size() == points.size());
        assert(solver.queries.size() == queries.size());
        for (int i = 0; i < (int)points.size(); ++i) {
            auto a = solver.points[i], b = points[i];
            assert(tie(a.x, a.y, a.w) == tie(b.x, b.y, b.w));
        }
        for (int i = 0; i < (int)queries.size(); ++i) {
            auto a = solver.queries[i], b = queries[i];
            assert(tie(a.l, a.d, a.r, a.u) == tie(b.l, b.d, b.r, b.u));
        }
    }
}

struct Weight {
    long long value = 0;
    void operator+=(Weight other) { value += other.value; }
    Weight operator-(Weight other) const { return {value - other.value}; }
};

inline void wide_coordinate_check() {
    constexpr long long b = 1000000000000000000LL;
    StaticRectangleSum<Weight, long long> solver;
    const vector<tuple<long long, long long, int>> points{
        {-b, b - 1, 7}, {-b, b - 1, -2}, {b - 1, -b, 11}, {b, b, 13}, {0, 0, -3}
    };
    const vector<long long> edges{-b, -b + 1, -1, 0, 1, b - 1, b};
    vector<long long> expected;
    for (auto l : edges) for (auto r : edges) if (l <= r) {
        for (auto d : edges) for (auto u : edges) if (d <= u) {
            solver.add_query(l, d, r, u);
            long long sum = 0;
            for (auto [x, y, w] : points) {
                if (l <= x && x < r && d <= y && y < u) sum += w;
            }
            expected.push_back(sum);
        }
    }
    for (auto [x, y, w] : points) solver.add_point(x, y, {w});
    auto sums = solver.solve();
    assert(sums.size() == expected.size());
    for (size_t i = 0; i < sums.size(); ++i) assert(sums[i].value == expected[i]);
}

template<class Coord>
inline void rank_check(int n, int q) {
    StaticRectangleSum<long long, Coord> solver;
    mt19937_64 rng(43);
    auto coord = [&]() -> Coord {
        switch (rng() % 6) {
            case 0: return numeric_limits<Coord>::lowest();
            case 1: return numeric_limits<Coord>::max();
            case 2: return 0;
            case 3: return Coord(3) / 2;
            default: return Coord(rng());
        }
    };
    for (int i = 0; i < n; ++i) {
        Coord x = coord(), y = coord();
        solver.add_point(x, y, (int)(rng() % 100) - 50);
    }
    for (int i = 0; i < q; ++i) {
        Coord l = coord(), r = coord(), d = coord(), u = coord();
        if (l > r) swap(l, r);
        if (d > u) swap(d, u);
        solver.add_query(l, d, r, u);
    }
    check(solver);
}

struct Position {
    int x;
    bool operator<(Position p) const { return x < p.x; }
};

inline void sweep_check() {
    StaticRectangleSum<Weight, Position> solver;
    vector<long long> expected;
    for (int i = -3; i < 130; ++i) {
        solver.add_point({i / 8}, {i + 2}, {2 * i});
        solver.add_point({i / 8}, {i + 2}, {3 - i});
    }
    for (int l = 0; l <= 18; l += 3) {
        for (int r = l; r <= 18; r += 2) {
            for (int d : {-3, 0, 1, 7, 31, 64, 127}) for (int u = d; u < 134; ++u) {
                solver.add_query({l}, {d}, {r}, {u});
                long long s = 0;
                for (int i = -3; i < 130; ++i) {
                    if (l <= i / 8 && i / 8 < r && d <= i + 2 && i + 2 < u) s += i + 3;
                }
                expected.push_back(s);
            }
        }
    }
    auto a = solver.solve();
    assert(a.size() == expected.size());
    for (size_t i = 0; i < a.size(); ++i) assert(a[i].value == expected[i]);

    StaticRectangleSum<long long> grid;
    for (int i = 0; i <= 65536; ++i) grid.add_point(i / 32, 2 * i, i - 300);
    for (int i = 0; i < 16; ++i) grid.add_query(i, i, i, 999999);
    check(grid);
    grid.queries.clear();
    for (int i = 0; i < 17; ++i) {
        int k = 1 << i;
        grid.add_query(0, k - 1, k / 32 + 1, k + 1);
        grid.add_query(k / 32, k, 2049, 2 * k + 1);
    }
    check(grid);

    StaticRectangleSum<long long> dense;
    dense.add_point(INT_MIN, INT_MAX, 13);
    dense.add_point(INT_MAX, INT_MIN, -7);
    dense.add_query(INT_MIN, INT_MIN, INT_MAX, INT_MAX);
    for (int i = -64; i <= 64; ++i) {
        dense.add_point(i, -i, i + 11);
        dense.add_query(i, -65, i + 1, 65);
        dense.add_query(-65, -i, 65, -i + 1);
    }
    check(dense);
    for (int i = -300; i <= 300; ++i) dense.add_point(i, i / 3, i - 5);
    check(dense);

    StaticRectangleSum<long long> gap;
    gap.add_point(-100000, -100000, 1);
    gap.add_point(100000, 100000, 2);
    gap.add_query(-100000, -100000, 0, 0);
    gap.add_query(-1, -1, 1, 1);
    gap.add_query(0, 0, 100001, 100001);
    check(gap);
    for (int i = -8; i <= 8; ++i) gap.add_point(10000 * i, 10000 * i, i + 3);
    check(gap);
}

int main() {
    sweep_check();
    for (int n : {255, 256, 257}) rank_check<int>(n, 128);
    rank_check<signed char>(2048, 501);
    rank_check<unsigned short>(1025, 137);
    rank_check<int>(65537, 71);
    rank_check<long long>(18000, 43);
    rank_check<unsigned long long>(4096, 231);
    rank_check<int>(31, 9000);
    rank_check<double>(1031, 54);
    wide_coordinate_check();
    StaticRectangleSum<long long> boundaries;
    const vector<int> bounds = {INT_MIN, 9, 10, 11, 29, 30, 31, INT_MAX};
    for (int d : bounds) for (int u : bounds) if (d <= u) boundaries.add_query(0, d, 3, u);
    check(boundaries);
    boundaries.add_point(1, 10, 7);
    boundaries.add_point(1, 10, -2);
    boundaries.add_point(2, 30, -3);
    check(boundaries);
    boundaries.add_point(0, 11, 4);
    boundaries.add_query(1, 10, 2, 11);
    check(boundaries);

    StaticRectangleSum<long long> regression;
    regression.add_point(10, 100, 7);
    regression.add_query(0, 50, 20, 150);
    assert(regression.solve() == vector<long long>{7});
    assert(regression.solve() == vector<long long>{7});
    check(regression);

    mt19937 rng(96);
    const vector<int> coords = {INT_MIN, -100, -1, 0, 1, 50, 100, 150, INT_MAX};
    for (int tc = 0; tc < 300; ++tc) {
        StaticRectangleSum<long long> solver;
        check(solver);
        auto coord = [&]() { return coords[rng() % coords.size()]; };
        for (int step = 0; step < 50; ++step) {
            if (rng() % 2) {
                int x = coord(), y = coord();
                long long w = int(rng() % 101) - 50;
                solver.add_point(x, y, w);
                if (rng() % 3 == 0) solver.add_point(x, y, w);
            } else {
                int l = coord(), r = coord(), d = coord(), u = coord();
                if (l > r) swap(l, r);
                if (d > u) swap(d, u);
                solver.add_query(l, d, r, u);
            }
            if (step % 10 == 0) check(solver);
        }
        check(solver);
    }
}
