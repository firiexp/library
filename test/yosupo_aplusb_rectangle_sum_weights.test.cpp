#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_base.cpp"
#include "../datastructure/range_query_2d/fenwick_tree_2d.cpp"
#include "../datastructure/range_query_2d/point_add_rectangle_sum.cpp"
#include "../datastructure/range_query_2d/fenwick_tree_2d.cpp"

template<class T, class Coord>
inline void check(bool modular, Coord bound) {
    PointAddRectangleSum<T, Coord> dense;
    for (int w = -15; w <= 16; ++w) dense.add_point(3, 4, T(w));
    assert(dense.solve().empty());
    dense.add_query(3, 4, 4, 5);
    dense.add_point(3, 4, T(-20));
    dense.add_point(-2, 1, T(7));
    dense.add_query(-2, 1, 4, 5);
    assert((dense.solve() == vector<T>{T(16), T(3)}));

    const vector<Coord> coords = {-bound, -bound + 1, -16777217, -1, 0, 1, 16777215, 16777216, 16777217, bound - 1, bound};
    mt19937 rng(63);
    for (int tc = 0; tc < 100; ++tc) {
        PointAddRectangleSum<T, Coord> solver;
        vector<tuple<Coord, Coord, ll>> points;
        vector<T> expected;
        assert(solver.solve().empty());
        const int prefix_lengths[] = {0, 4, 64, 100};
        int prefix = prefix_lengths[tc / 4 % 4];
        for (int step = 0; step < 100; ++step) {
            auto coord = [&]() { return coords[rng() % coords.size()]; };
            bool update = step < prefix || (step > prefix && (prefix == 0 ? step % 2 : rng() % 2));
            if (update) {
                Coord x = coord(), y = coord();
                if (tc % 4 == 1 || tc % 4 == 3) x = -1;
                if (tc % 4 == 2 || tc % 4 == 3) y = 0;
                ll w = int(rng() % 21) - 10;
                if (modular) w += (int(rng() % 3) - 1LL) * 998244353;
                solver.add_point(x, y, T(w));
                points.emplace_back(x, y, w);
            } else {
                Coord l = coord(), r = coord(), d = coord(), u = coord();
                if (l > r) swap(l, r);
                if (d > u) swap(d, u);
                solver.add_query(l, d, r, u);
                ll sum = 0;
                for (auto [x, y, w] : points)
                    if (l <= x && x < r && d <= y && y < u) sum += w;
                expected.push_back(T(sum));
            }
            if (step % 25 == 0) assert(solver.solve() == expected);
        }
        assert(solver.solve() == expected);
        assert(solver.solve() == expected);
    }
}

struct Coordinate {
    long long value;

    Coordinate(long long value) : value(value) {}
    bool operator<(Coordinate other) const { return value < other.value; }
};

struct Weight {
    long long value;

    Weight(long long value = 0) : value(value) {}
    Weight &operator+=(Weight other) {
        value += other.value;
        return *this;
    }
    Weight operator-(Weight other) const { return value - other.value; }
    bool operator==(Weight other) const { return value == other.value; }
};

inline void check_generic() {
    PointAddRectangleSum<Weight, Coordinate> solver;
    solver.add_point(LLONG_MIN, LLONG_MIN, 7);
    solver.add_query(LLONG_MIN, LLONG_MIN, LLONG_MAX, LLONG_MAX);
    solver.add_point(LLONG_MAX, LLONG_MAX, 100);
    solver.add_point(0, 0, -3);
    solver.add_query(LLONG_MIN, LLONG_MIN, LLONG_MAX, LLONG_MAX);
    solver.add_query(LLONG_MIN, LLONG_MIN, LLONG_MIN, LLONG_MAX);
    assert((solver.solve() == vector<Weight>{7, 4, 0}));
}

inline void check_ranks() {
    PointAddRectangleSum<ll, ll> solver;
    vector<tuple<ll, ll, ll>> points;
    vector<ll> expected;
    for (int i = 0; i < 1300; ++i) {
        ll x = i == 0 ? LLONG_MIN : i == 1 ? LLONG_MAX : i * 73 % 1201;
        ll y = i * 937 % 1093;
        solver.add_point(x, y, i - 700);
        points.emplace_back(x, y, i - 700);
        ll l = i % 2 ? LLONG_MIN : i % 300;
        ll r = i % 3 ? i % 300 + 97 : LLONG_MAX;
        solver.add_query(l, y, r, y + 101);
        ll sum = 0;
        for (auto [a, b, w] : points) {
            if (l <= a && a < r && y <= b && b < y + 101) sum += w;
        }
        expected.push_back(sum);
    }
    assert(solver.solve() == expected);
}

inline void check_skewed_queries() {
    mt19937_64 rng(527);
    for (int q : {1, 32, 33, 129, 1300}) {
        PointAddRectangleSum<Weight, Coordinate> solver;
        vector<tuple<ll, ll, ll>> points;
        vector<Weight> expected;
        for (int i = 0; i < 2000; ++i) {
            ll x = int(rng() % 71) - 35;
            ll y = int(rng() % 89) - 44;
            if (i * q / 2000 == (i + 1) * q / 2000) {
                solver.add_point(x, y, i - 1100);
                points.emplace_back(x, y, i - 1100);
            } else {
                ll r = i % 5 ? x + 14 : x, u = y + 37;
                solver.add_query(x, y, r, u);
                ll sum = 0;
                for (auto [a, b, w] : points) {
                    if (x <= a && a < r && y <= b && b < u) sum += w;
                }
                expected.emplace_back(sum);
            }
        }
        assert(solver.solve() == expected);
    }
}

int main() {
    check_skewed_queries();
    check_ranks();
    check_generic();
    PointAddRectangleSum<ll> repeated;
    repeated.add_query(-2, 3, -1, 4);
    vector<ll> expected{0};
    ll total = 0;
    for (ll w : {3, -5, 0, 9}) {
        repeated.add_point(-2, 3, w);
        repeated.add_query(-2, 3, -1, 4);
        total += w;
        expected.push_back(total);
        assert(repeated.solve() == expected);
    }
    assert(repeated.solve() == expected);
    PointAddRectangleSum<modint<998244353>> modular;
    modular.add_point(0, 0, 1);
    modular.add_query(0, 0, 1, 1);
    assert(modular.solve() == vector<modint<998244353>>{1});
    PointAddRectangleSum<float> floating;
    floating.add_point(0, 16777216, 1.0f);
    floating.add_query(0, 16777216, 1, 16777217);
    assert(floating.solve() == vector<float>{1.0f});
    check<modint<998244353>>(true, 1000000000);
    check<float>(false, 1000000000);
    check<long long>(false, 1000000000);
    check<long long>(false, 1000000000000000000LL);
}
