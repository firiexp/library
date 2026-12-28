#define STANDALONE
#include <bits/stdc++.h>
using namespace std;

#include "../math/integer/biginteger.cpp"
#include "../datastructure/range_query_2d/kd_tree.cpp"

using Tree = KDTree<long long>;
using Point = Tree::Point;
using Distance = Tree::Distance;

inline void check(const vector<Point>& points, long long x, long long y, Distance radius_squared,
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
    constexpr int shift = (numeric_limits<Distance>::digits - 3) / 2;
    constexpr long long low = -(1LL << shift), high = (1LL << shift) - 1;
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
        Distance radius = wide() >> 1;
#if defined(__SIZEOF_INT128__)
        radius = (radius << 64) | wide();
#endif
        check(points, coord(wide), coord(wide), radius, lo, lo, hi, hi);
    }

    Tree balance({{0, 0, hi}, {1, 0, 1}, {2, 0, -1}});
    assert(balance.sum(0, 0, 3, 1) == hi);
    assert(balance.sum(1, 0, 3, 1) == 0);
#if defined(__SIZEOF_INT128__)
    using I = __int128_t;
    constexpr I mx = numeric_limits<I>::max(), mn = numeric_limits<I>::lowest();
    KDTree<I> wide_sum({{0, 0, mx}, {1, 0, 1}, {2, 0, -1}, {3, 0, mn}, {4, 0, -1}, {5, 0, 1}});
    assert(wide_sum.sum(0, 0, 3, 1) == mx);
    assert(wide_sum.sum(3, 0, 6, 1) == mn);
    assert(wide_sum.sum(0, 0, 6, 1) == -1);
#endif

    for (int n : {8, 31, 32, 33, 64, 65, 511, 512, 513, 4095, 4096, 4097, 32771}) {
        vector<Point> a(n);
        for (int i = 0; i < n; ++i) {
            long long x = i % 3 == 0 ? coord(wide) : values[wide() % values.size()];
            long long y = i % 2 ? coord(wide) : (long long)(wide() % 31);
            a[i] = {x, y, (long long)(wide() % 201) - 100};
        }
        Tree tree(a);
        for (int j = 0; j < 90; ++j) {
            long long l = coord(wide), d = coord(wide), r = coord(wide), u = coord(wide);
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            if (j % 3 == 0) l = lo, r = hi;
            if (j % 3 == 1) d = 0, u = 31;
            long long expected = 0;
            vector<int> list, actual;
            for (int i = 0; i < n; ++i) {
                if (l <= a[i].x && a[i].x < r && d <= a[i].y && a[i].y < u) {
                    expected += a[i].w;
                    list.push_back(i);
                }
            }
            assert(tree.sum(l, d, r, u) == expected);
            tree.enumerate_rectangle(l, d, r, u, [&](int i) { actual.push_back(i); });
            sort(actual.begin(), actual.end());
            assert(list == actual);
        }
    }
    for (long long edge : {(1LL << 31) - 1, 1LL << 31, 1LL << 32, hi}) {
        vector<Point> a;
        for (int i = 0; i < 80; ++i) a.push_back({-edge + i, edge - 2 * i, i});
        check(a, 0, 0, numeric_limits<Distance>::max(), -edge, -edge, edge, edge);
    }
    for (long long edge : {(1LL << 31) - 1, 1LL << 31, (1LL << 32) + 1}) {
        for (int j = 0; j < 32; ++j) {
            vector<Point> a(32, {hi - edge, lo + edge, 1});
            a[j].x += 2;
            check(a, hi, lo, numeric_limits<Distance>::max(), lo, lo, hi, hi);
        }
    }

    for (long long width : {(1LL << 31) - 1, 1LL << 31, (1LL << 32) - 2, (1LL << 32) - 1, 1LL << 32}) {
        for (long long dx : {width, width / 2}) {
            vector<Point> a{{lo, hi, -3}, {lo + dx, hi - width, 7}};
            auto next = [&](long long bound) { return (long long)(wide() % (bound + 1)); };
            for (int i = 0; i < 1079; ++i)
                a.push_back({lo + next(dx), hi - next(width), next(62) - 31});
            long long x = lo + dx / 2, y = hi - width / 2;
            check(a, x, y, numeric_limits<Distance>::max(), lo, y, hi, hi);
            check(a, hi, lo, 1, x, lo, lo + dx, hi);
            Tree tree(a);
            for (int i = 0; i < 96; ++i) {
                long long l = lo + next(dx), r = lo + next(dx);
                long long d = hi - next(width), u = hi - next(width);
                if (l > r) swap(l, r);
                if (d > u) swap(d, u);
                if (i & 1) r = hi;
                if (i & 2) d = lo;
                long long sum = 0;
                for (auto p : a)
                    if (l <= p.x && p.x < r && d <= p.y && p.y < u) sum += p.w;
                assert(tree.sum(l, d, r, u) == sum);
            }
            assert(tree.sum(lo + dx + 1, lo, hi, hi) == 0);
            assert(tree.sum(lo, lo, hi, hi - width) == 0);
        }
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
