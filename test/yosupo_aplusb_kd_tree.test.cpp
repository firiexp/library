#define STANDALONE
#include <bits/stdc++.h>
using namespace std;

#include "../math/integer/biginteger.cpp"
#include "../datastructure/range_query_2d/kd_tree.cpp"

using Tree = KDTree<long long>;
using Point = Tree::Point;
using Distance = Tree::Distance;

void check(const vector<Point>& points, long long x, long long y, Distance radius_squared,
           long long l, long long d, long long r, long long u) {
    Tree tree(points);
    long long expected_sum = 0;
    vector<int> expected_ids, ids, rectangle_ids;
    vector<BigInteger> distances;
    for (int i = 0; i < (int)points.size(); ++i) {
        const auto& [px, py, w] = points[i];
        BigInteger dx = BigInteger(x) - px, dy = BigInteger(y) - py;
        distances.push_back(dx * dx + dy * dy);
        if (distances.back() <= radius_squared) expected_ids.push_back(i);
        if (l <= px && px < r && d <= py && py < u) {
            expected_sum += w;
            rectangle_ids.push_back(i);
        }
    }
    int nearest = tree.nearest(x, y);
    if (points.empty()) {
        assert(nearest == -1);
    } else {
        assert(0 <= nearest && nearest < (int)points.size());
        assert(distances[nearest] == *min_element(distances.begin(), distances.end()));
    }
    tree.enumerate_within(x, y, radius_squared, [&](int id) { ids.push_back(id); });
    sort(ids.begin(), ids.end());
    assert(ids == expected_ids);
    ids.clear();
    tree.enumerate_rectangle(l, d, r, u, [&](int id) { ids.push_back(id); });
    sort(ids.begin(), ids.end());
    assert(ids == rectangle_ids);
    assert(tree.sum(l, d, r, u) == expected_sum);
}

struct Weight {
    long long value = 0;

    Weight& operator+=(const Weight& other) {
        value += other.value;
        return *this;
    }
};

int main() {
    constexpr long long low = -(1LL << 62), high = (1LL << 62) - 1;
    Distance span = Distance(high) - low;
    check({}, 0, 0, 0, -1, -1, 1, 1);
    vector<Point> corners{{low, low, 1}, {high, high, 2}, {high, high, -3}, {low, high, 9}};
    check(corners, low, low, 2 * span * span, low, low, high, high + 1);
    check(corners, low, low, 2 * span * span - 1, low, low, high + 1, high);
    check(corners, low, low, 0, low, low, high + 1, high + 1);
    check(corners, low, low, 0, high, low, high + 1, high + 1);
    check(corners, high, high, 0, high, high, high + 1, high + 1);
    check({{high, high, 1}}, low, low, 0, low, low, high, high);
    check({{-1, 0, 1}, {1, 0, 2}, {1, 0, -3}}, 0, 0, 1, -1, 0, 1, 1);
    check(vector<Point>(100, {2, 3, -1}), 2, 3, -1, 2, 2, 2, 4);

    constexpr long long lo = LLONG_MIN, hi = LLONG_MAX;
    check({{lo, 0, 1}, {hi, 0, 1}}, lo, 0, 0, lo, lo, hi, hi);
    check({{hi, 1LL << 33, 1}, {hi, 0, 2}}, lo, 0, 0, lo, lo, hi, hi);
    check({{hi, hi, 1}, {hi, hi - 1, 2}, {hi - 1, hi, 3}}, lo, lo, 0, lo, lo, hi, hi);
    vector<long long> values{lo, lo + 1, -1, 0, 1, hi - 1, hi};
    vector<Point> grid;
    for (auto x : values) for (auto y : values) grid.push_back({x, y, 1});
    for (auto x : values) for (auto y : values) {
        check(grid, x, y, 0, lo, lo, hi, hi);
        check(grid, x, y, numeric_limits<Distance>::max(), lo, lo, hi, hi);
    }

    for (int n : {31, 32, 33, 63, 64, 65, 127, 128, 129, 4097}) {
        vector<Point> points;
        vector<KDTree<Weight>::Point> weighted;
        long long expected = 0;
        for (int i = 0; i < n; ++i) {
            long long x = values[i % values.size()];
            long long y = values[(i / values.size()) % values.size()];
            int w = i % 9 - 4;
            points.push_back({x, y, w});
            weighted.push_back({x, y, {w}});
            if (lo <= x && x < hi && -1 <= y && y < hi) expected += w;
        }
        check(points, hi, lo, numeric_limits<Distance>::max(), lo, -1, hi, hi);
        check(points, 0, 0, 1, -1, lo, hi, hi);
        check(points, 0, 0, 0, lo, lo, 0, 1);
        KDTree<Weight> tree(weighted);
        assert(tree.sum(lo, -1, hi, hi).value == expected);
    }
    check(vector<Point>(4097, {hi, lo, 2}), lo, hi, 0, lo, lo, hi, hi);
    check(vector<Point>(4097, {lo, 0, 1}), lo, 0, 0, lo, lo, lo + 1, hi);

    mt19937_64 wide(771);
    uniform_int_distribution<long long> coord(lo, hi);
    for (int t = 0; t < 500; ++t) {
        vector<Point> points(1 + wide() % 40);
        for (auto& p : points) p = {coord(wide), coord(wide), 1};
        Distance radius = Distance(wide() >> 1) << 64 | wide();
        check(points, coord(wide), coord(wide), radius, lo, lo, hi, hi);
    }

    mt19937 rng(745);
    auto coordinate = [&] { return (int)(rng() % 21) - 10; };
    for (int t = 0; t < 1500; ++t) {
        vector<Point> points(rng() % 100);
        for (auto& p : points) p = {coordinate(), t % 3 ? coordinate() : 0, coordinate()};
        check(points, coordinate(), coordinate(), rng() % 400,
              coordinate(), coordinate(), coordinate(), coordinate());
    }
}
