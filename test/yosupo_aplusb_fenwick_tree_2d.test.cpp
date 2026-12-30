#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/range_query_2d/fenwick_tree_2d.cpp"

struct Weight {
    long long value;
    explicit Weight(long long value = 0) : value(value) {}
    Weight &operator+=(Weight other) {
        value += other.value;
        return *this;
    }
    Weight operator-(Weight other) const { return Weight(value - other.value); }
};

inline void boundary_check() {
    for (int n : {0, 1, 2, 3, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65}) {
        for (int mode = 0; mode < 3; ++mode) {
            FenwickTree2D<Weight> fw;
            vector<tuple<int, int, long long>> points;
            for (int i = 0; i < n; ++i) {
                int x = mode == 1 ? 0 : 2 * i - n;
                int y = mode == 2 ? 0 : 2 * ((i * 17) % n) - n;
                fw.add_point(x, y);
                points.emplace_back(x, y, i % 7 - 3);
            }
            fw.build();
            for (auto [x, y, w] : points) fw.add(x, y, Weight(w));
            auto check_rectangle = [&](int l, int d, int r, int u) {
                long long expected = 0;
                for (auto [x, y, w] : points) {
                    if (l <= x && x < r && d <= y && y < u) expected += w;
                }
                assert(fw.sum(l, d, r, u).value == expected);
            };
            for (int l = -n - 1; l <= n + 1; ++l) {
                for (int r = l; r <= n + 1; ++r) {
                    check_rectangle(l, -n - 1, r, n + 1);
                    check_rectangle(-n - 1, l, n + 1, r);
                    check_rectangle(l, l, r, r);
                }
            }
        }
    }
}

inline void check(vector<pair<int, int>> points, mt19937 &rng) {
    FenwickTree2D<long long> fw;
    map<pair<int, int>, long long> values;
    for (auto [x, y] : points) {
        int id = fw.add_point(x, y);
        assert(id == int(fw.points.size()) - 1);
        values[{x, y}] = 0;
    }
    fw.build();
    assert(fw.points == points);
    assert(fw.sum(INT_MAX, INT_MAX) == 0);
    fw.prepare_updates();
    for (int step = 0; step < 100; ++step) {
        if (!points.empty()) {
            int id = rng() % points.size();
            auto [x, y] = points[id];
            long long w = int(rng() % 201) - 100;
            if (step % 2) fw.add(id, w);
            else fw.add(x, y, w);
            values[{x, y}] += w;
        }
        const vector<int> coords{INT_MIN, -1000000000, -7, -1, 0, 1, 7, 1000000000, INT_MAX};
        int l = coords[rng() % coords.size()], r = coords[rng() % coords.size()];
        int d = coords[rng() % coords.size()], u = coords[rng() % coords.size()];
        if (l > r) swap(l, r);
        if (d > u) swap(d, u);
        long long expected = 0, prefix = 0;
        for (auto [point, w] : values) {
            auto [x, y] = point;
            if (l <= x && x < r && d <= y && y < u) expected += w;
            if (x < r && y < u) prefix += w;
        }
        const auto &view = fw;
        assert(view.sum(l, d, r, u) == expected);
        assert(view.sum(r, u) == prefix);
        assert(fw.sum(l, d, l, u) == 0);
        assert(fw.sum(l, d, r, d) == 0);
    }
}

inline void weighted_check() {
    mt19937 rng(328);
    for (int tc = 0; tc < 240; ++tc) {
        int n = tc % 60;
        FenwickTree2D<Weight> bulk, incremental;
        vector<Weight> initial(tc % 4 == 0 ? 0 : tc % 4 == 1 ? n / 3 : n);
        vector<pair<int, int>> points;
        vector<long long> weights(n);
        for (int i = 0; i < n; ++i) {
            int x = tc % 5 == 0 ? 0 : int(rng() % 9) - 4;
            int y = tc % 5 == 1 ? 0 : int(rng() % 9) - 4;
            points.emplace_back(x, y);
            bulk.add_point(x, y);
            incremental.add_point(x, y);
            if (i < int(initial.size())) {
                weights[i] = int(rng() % 21) - 10;
                initial[i] = Weight(weights[i]);
            }
        }
        bulk.build(initial);
        incremental.build();
        for (int i = 0; i < int(initial.size()); ++i) {
            incremental.add(points[i].first, points[i].second, initial[i]);
        }
        assert(bulk.points == points);
        for (int step = 0; step < 4; ++step) {
            if (step == 1) bulk.prepare_updates();
            for (int l = -5; l <= 5; ++l) for (int r = l; r <= 5; ++r) {
                for (int d = -5; d <= 5; ++d) for (int u = d; u <= 5; ++u) {
                    long long expected = 0;
                    for (int i = 0; i < n; ++i) {
                        auto [x, y] = points[i];
                        if (l <= x && x < r && d <= y && y < u) expected += weights[i];
                    }
                    assert(bulk.sum(l, d, r, u).value == expected);
                    assert(incremental.sum(l, d, r, u).value == expected);
                }
            }
            if (n) {
                int i = rng() % n;
                int delta = int(rng() % 21) - 10;
                weights[i] += delta;
                if (step) bulk.add(i, Weight(delta));
                else bulk.add(points[i].first, points[i].second, Weight(delta));
                incremental.add(points[i].first, points[i].second, Weight(delta));
            }
        }
    }
}

inline void wide_coordinate_check() {
    constexpr long long b = 1000000000000000000LL;
    const vector<long long> edges{LLONG_MIN, LLONG_MIN + 1, -b, -b + 1, 0, b - 1, b, LLONG_MAX - 1, LLONG_MAX};
    for (int initial_count : {0, 2, int(2 * edges.size() * edges.size())}) {
        FenwickTree2D<long long, long long> fw;
        vector<pair<long long, long long>> points;
        vector<long long> weights;
        for (auto x : edges) for (auto y : edges) {
            points.emplace_back(x, y);
            points.emplace_back(x, y);
        }
        for (auto [x, y] : points) fw.add_point(x, y);
        for (int i = 0; i < initial_count; ++i) weights.push_back(i - 8);
        fw.build(weights);
        fw.prepare_updates();
        weights.resize(points.size());
        for (int id = 0; id < (int)points.size(); ++id) {
            auto [x, y] = points[id];
            if (id % 2) fw.add(id, -5);
            else fw.add(x, y, -5);
            weights[id] -= 5;
        }
        for (auto l : edges) for (auto r : edges) if (l <= r) {
            for (auto d : edges) for (auto u : edges) if (d <= u) {
                long long sum = 0, prefix = 0;
                for (int id = 0; id < (int)points.size(); ++id) {
                    auto [x, y] = points[id];
                    if (x < r && y < u) prefix += weights[id];
                    if (l <= x && x < r && d <= y && y < u) sum += weights[id];
                }
                assert(fw.sum(r, u) == prefix);
                assert(fw.sum(l, d, r, u) == sum);
            }
        }
    }
}

template<class Coord>
inline void clustered_check() {
    mt19937_64 rng(654);
    auto coord = [&]() -> Coord {
        switch (rng() % 5) {
            case 0: return numeric_limits<Coord>::lowest();
            case 1: return numeric_limits<Coord>::max();
            case 2: return Coord(rng() % 1024) / 8;
            default: return Coord(rng() >> 1);
        }
    };
    constexpr int n = 4097;
    FenwickTree2D<long long, Coord> fw;
    vector<pair<Coord, Coord>> p(n);
    vector<long long> w(n / 2);
    for (auto& [x, y] : p) {
        x = coord();
        y = coord();
        fw.add_point(x, y);
    }
    for (auto& v : w) v = int(rng() % 201) - 100;
    fw.build(w);
    w.resize(n);
    for (int step = 0; step < 1000; ++step) {
        if (step == 100) fw.prepare_updates();
        int id = rng() % n, delta = int(rng() % 201) - 100;
        if (step >= 100 && step % 2) fw.add(id, delta);
        else fw.add(p[id].first, p[id].second, delta);
        w[id] += delta;
        Coord l = coord(), r = coord(), d = coord(), u = coord();
        if (r < l) swap(l, r);
        if (u < d) swap(d, u);
        long long prefix = 0, sum = 0;
        for (int i = 0; i < n; ++i) {
            auto [x, y] = p[i];
            if (x < r && y < u) {
                prefix += w[i];
                if (l <= x && d <= y) sum += w[i];
            }
        }
        assert(fw.sum(r, u) == prefix);
        assert(fw.sum(l, d, r, u) == sum);
    }
}

template<class Coord>
inline void rank_paths() {
    mt19937 rng(734572);
    for (int n : {127, 128, 129, 1023, 1024, 1025, 2016, 2048, 2145}) {
        for (int shape = 0; shape < 7; ++shape) {
            FenwickTree2D<Weight, Coord> fw;
            vector<pair<Coord, Coord>> p;
            vector<Weight> w(n * 3 / 4);
            for (int i = 0; i < n; ++i) {
                int x = i - n / 2, y = x;
                if (shape == 1) y = -x;
                if (shape == 2) x = i / 32 - 32, y = i % 32 - 16;
                if (shape == 3) x = i % 33, y = i % 65;
                if (shape == 4) y = i % 7;
                if (shape == 5) x = i % 7;
                if (shape == 6) x = (i / 3) % 67, y = (i / 3) % 31;
                p.emplace_back(x, y);
            }
            if (shape >= 3) shuffle(p.begin(), p.end(), rng);
            for (auto &v : w) v = Weight(int(rng() % 2001) - 1000);
            for (int i = 0; i < n; ++i) {
                int id = fw.add_point(p[i].first, p[i].second);
                assert(id == i);
            }
            fw.build(w);
            assert(fw.points == p);
            w.resize(n);
            auto test = [&](const auto &tree) {
                for (int it = 0; it < 90; ++it) {
                    auto [l, d] = p[rng() % n];
                    auto [r, u] = p[rng() % n];
                    if (r < l) swap(l, r);
                    if (u < d) swap(u, d);
                    long long prefix = 0, area = 0;
                    for (int i = 0; i < n; ++i) {
                        auto [x, y] = p[i];
                        if (x < r && y < u) {
                            prefix += w[i].value;
                            if (l <= x && d <= y) area += w[i].value;
                        }
                    }
                    assert(tree.sum(r, u).value == prefix);
                    assert(tree.sum(l, d, r, u).value == area);
                }
            };
            test(fw);
            for (int i = 0; i < n; ++i) {
                fw.add(p[i].first, p[i].second, Weight(i));
                w[i] += Weight(i);
            }
            fw.prepare_updates();
            auto copy = fw;
            test(copy);
            for (int i = 0; i < n; ++i) {
                copy.add(i, Weight(-2 * i));
                w[i] += Weight(-2 * i);
            }
            test(copy);
        }
    }
}

struct Coordinate {
    int v;
    Coordinate(int x) : v(x) {}
    bool operator<(Coordinate b) const { return v < b.v; }
    bool operator<=(Coordinate b) const { return v <= b.v; }
    bool operator==(Coordinate b) const { return v == b.v; }
    bool operator!=(Coordinate b) const { return v != b.v; }
};

int main() {
    rank_paths<Coordinate>();
    rank_paths<int>();
    rank_paths<short>();
    wide_coordinate_check();
    clustered_check<long long>();
    clustered_check<unsigned long long>();
    clustered_check<double>();
    weighted_check();
    boundary_check();
    mt19937 rng(112);
    check({}, rng);
    check({{INT_MIN, INT_MIN}, {INT_MAX, INT_MAX}, {0, 0}, {0, 0}}, rng);
    for (int tc = 0; tc < 1000; ++tc) {
        vector<pair<int, int>> points;
        for (int i = 0; i < tc % 65; ++i) {
            int x = int(rng() % 21) - 10;
            int y = tc % 4 == 0 ? 7 : int(rng() % 21) - 10;
            if (tc % 4 == 1) x = int(rng() % 3) - 1;
            points.push_back({x, y});
            if (rng() % 3 == 0) points.push_back({x, y});
        }
        if (tc % 4 == 2) sort(points.begin(), points.end());
        check(points, rng);
    }
}
