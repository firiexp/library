#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_base.cpp"
#include "../datastructure/range_query_2d/rectangle_add_point_get.cpp"

template<class T, class Coord>
inline void check(Coord lo, Coord hi) {
    mt19937 rng(200);
    vector<Coord> coords = {lo, lo + 1, -1000000000, -3, -2, -1, 0, 1, 2, 3, 1000000000, hi - 1, hi};
    for (int tc = 0; tc < 300; ++tc) {
        RectangleAddPointGet<T, Coord> solver;
        vector<array<Coord, 4>> rectangles;
        vector<T> weights, expected;
        auto add = [&](Coord l, Coord d, Coord r, Coord u, T w) {
            solver.add_rectangle(l, d, r, u, w);
            rectangles.push_back({l, d, r, u});
            weights.push_back(w);
        };
        auto query = [&](Coord x, Coord y) {
            solver.add_query(x, y);
            T sum = 0;
            for (int i = 0; i < (int)rectangles.size(); ++i) {
                auto [l, d, r, u] = rectangles[i];
                if (l <= x && x < r && d <= y && y < u) sum += weights[i];
            }
            expected.push_back(sum);
        };
        assert(solver.solve().empty());
        for (Coord x : coords) query(x, 0);
        assert(solver.solve() == expected);
        if (tc % 3 != 0) {
            add(-2, -3, 2, 3, 7);
            add(-2, -3, 2, 3, -4);
            add(0, -3, 0, 3, 100);
            add(-2, 0, 2, 0, 200);
        }
        for (Coord x : coords) for (Coord y : coords) query(x, y);
        assert(solver.solve() == expected);
        for (int step = 0; step < 100; ++step) {
            auto coord = [&]() { return coords[rng() % coords.size()]; };
            if (tc % 3 != 0 && step % 2 == 0) {
                Coord l = coord(), r = coord(), d = coord(), u = coord();
                if (l > r) swap(l, r);
                if (d > u) swap(d, u);
                add(l, d, r, u, int(rng() % 61) - 30);
            } else {
                query(coord(), coord());
            }
            if (step % 25 == 0) assert(solver.solve() == expected);
        }
        assert(solver.solve() == expected);
        assert(solver.solve() == expected);
    }
}

inline void check_dense() {
    RectangleAddPointGet<modint<998244353>, long long> solver;
    long long x = LLONG_MIN, y = LLONG_MAX - 2;
    for (int i = 0; i < 100; ++i) {
        solver.add_rectangle(x, y, x + 2, y + 2, 3);
        solver.add_query(x, y + 1);
        solver.add_query(x + 2, y + 1);
        solver.add_query(x + 1, y + 2);
    }
    auto answers = solver.solve();
    for (int i = 0; i < 100; ++i) {
        assert(answers[3 * i] == 3 * (i + 1));
        assert(answers[3 * i + 1] == 0);
        assert(answers[3 * i + 2] == 0);
    }
}

inline void check_dense_build() {
    mt19937 rng(2049);
    for (int m : {2, 7, 31, 64, 65}) {
        for (int prefix : {0, 1, 528, 529, 5000}) {
            RectangleAddPointGet<ll, ll> solver;
            vector<ll> values(m * m), expected;
            ll left = LLONG_MIN, bottom = LLONG_MAX - m + 1;
            auto add = [&](int l, int d, int r, int u, ll w) {
                solver.add_rectangle(left + l, bottom + d, left + r, bottom + u, w);
                for (int x = l; x < r; ++x) {
                    for (int y = d; y < u; ++y) values[x * m + y] += w;
                }
            };
            auto query = [&](int x, int y) {
                solver.add_query(left + x, bottom + y);
                expected.push_back(values[x * m + y]);
            };
            for (int i = 0; i < prefix; ++i) add(0, 0, m - 1, m - 1, i % 5 - 2);
            assert(solver.solve().empty());
            query(0, 0);
            for (int i = 0; i < 5000; ++i) {
                int x = rng() % m, y = rng() % m;
                if (i % 3) query(x, y);
                else {
                    int r = rng() % m, u = rng() % m;
                    add(min(x, r), min(y, u), max(x, r), max(y, u), i % 7 - 3);
                }
            }
            for (int x = 0; x < m; ++x) for (int y = 0; y < m; ++y) query(x, y);
            assert(solver.solve() == expected);
        }
    }
}

inline void check_ranks() {
    RectangleAddPointGet<ll, ll> solver;
    vector<ll> expected;
    for (int i = 0; i < 1300; ++i) {
        solver.add_rectangle(LLONG_MIN, i, LLONG_MAX, i + 7, 1);
        solver.add_rectangle(i, LLONG_MIN, i + 1, LLONG_MAX, 5);
        solver.add_query(i, i);
        solver.add_query(LLONG_MIN, i);
        solver.add_query(LLONG_MAX, i);
        expected.push_back(min(7, i + 1) + 5);
        expected.push_back(min(7, i + 1));
        expected.push_back(0);
    }
    assert(solver.solve() == expected);
}

inline void check_skewed_updates() {
    mt19937_64 rng(411);
    for (int m : {1, 32, 33, 129, 700, 1967}) {
        RectangleAddPointGet<ll, ull> solver;
        vector<array<ull, 4>> added;
        vector<ll> expected;
        for (int i = 0; i < 2000; ++i) {
            ull x = i % 5 == 0 ? 0 : rng();
            ull y = i % 7 == 0 ? ULLONG_MAX : rng();
            if (i * m / 2000 != (i + 1) * m / 2000) {
                ull r = i % 3 == 0 ? ULLONG_MAX : rng(), u = rng();
                if (r < x) swap(x, r);
                if (u < y) swap(y, u);
                added.push_back({x, y, r, u});
                solver.add_rectangle(x, y, r, u, (ll)added.size() - 311);
            } else {
                solver.add_query(x, y);
                ll sum = 0;
                for (int j = 0; j < (int)added.size(); ++j) {
                    auto [l, d, r, u] = added[j];
                    if (l <= x && x < r && d <= y && y < u) sum += j + 1 - 311;
                }
                expected.push_back(sum);
            }
        }
        solver.add_query(0, ULLONG_MAX);
        expected.push_back(0);
        assert(solver.solve() == expected);
    }
}

int main() {
    check_skewed_updates();
    check_ranks();
    check_dense();
    check_dense_build();
    check<long long>(INT_MIN, INT_MAX);
    check<long long>(-1000000000000000000LL, 1000000000000000000LL);
    check<modint<998244353>>(INT_MIN, INT_MAX);
}
