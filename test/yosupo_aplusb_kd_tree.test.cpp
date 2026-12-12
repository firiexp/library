#define STANDALONE
#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_query_2d/kd_tree.cpp"

using Tree = KDTree<long long>;
using Point = Tree::Point;
using Distance = Tree::Distance;

void check(const vector<Point>& points, long long x, long long y, Distance radius_squared,
           long long l, long long d, long long r, long long u) {
    Tree tree(points);
    long long expected_sum = 0;
    vector<int> expected_ids, ids;
    vector<Distance> distances;
    for (int i = 0; i < (int)points.size(); ++i) {
        const auto& [px, py, w] = points[i];
        Distance dx = Distance(x) - px, dy = Distance(y) - py;
        distances.push_back(dx * dx + dy * dy);
        if (distances.back() <= radius_squared) expected_ids.push_back(i);
        if (l <= px && px < r && d <= py && py < u) expected_sum += w;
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
    assert(tree.sum(l, d, r, u) == expected_sum);
}

int main() {
    constexpr long long low = -(1LL << 62), high = (1LL << 62) - 1;
    Distance span = Distance(high) - low;
    check({}, 0, 0, 0, -1, -1, 1, 1);
    vector<Point> corners{{low, low, 1}, {high, high, 2}, {high, high, -3}, {low, high, 9}};
    check(corners, low, low, 2 * span * span, low, low, high, high + 1);
    check(corners, low, low, 2 * span * span - 1, low, low, high + 1, high);
    check(corners, high, high, 0, high, high, high + 1, high + 1);
    check({{high, high, 1}}, low, low, 0, low, low, high, high);
    check({{-1, 0, 1}, {1, 0, 2}, {1, 0, -3}}, 0, 0, 1, -1, 0, 1, 1);
    check(vector<Point>(100, {2, 3, -1}), 2, 3, -1, 2, 2, 2, 4);

    mt19937 rng(745);
    auto coordinate = [&] { return (int)(rng() % 21) - 10; };
    for (int t = 0; t < 1500; ++t) {
        vector<Point> points(rng() % 100);
        for (auto& p : points) p = {coordinate(), t % 3 ? coordinate() : 0, coordinate()};
        check(points, coordinate(), coordinate(), rng() % 400,
              coordinate(), coordinate(), coordinate(), coordinate());
    }
}
