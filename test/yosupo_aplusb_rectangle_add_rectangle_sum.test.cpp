#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp"

#include "../datastructure/range_query_2d/point_add_rectangle_sum.cpp"

using ll = long long;
using Wide = __int128;

int main() {
    RectangleAddRectangleSum<long long> basic;
    basic.add_rectangle(0, 0, 2, 2, 2);
    basic.add_query(0, 0, 2, 2);
    basic.add_rectangle(0, 0, 2, 2, 3);
    basic.add_query(0, 0, 2, 2);
    basic.add_query(2, 0, 3, 2);
    basic.add_query(0, 2, 2, 3);
    basic.add_rectangle(1, 0, 1, 2, -7);
    basic.add_query(0, 0, 2, 0);
    basic.add_query(1, 1, 2, 2);
    assert((basic.solve() == vector<ll>{8, 20, 0, 0, 0, 5}));

    RectangleAddRectangleSum<Wide, ll> large;
    ll k = 3000000000LL;
    large.add_query(-k, -k, k, k);
    large.add_rectangle(-k, -k, k, k, -7);
    large.add_query(-k, -k, k, k);
    large.add_query(k - 1, k - 1, k, k);
    assert((large.solve() == vector<Wide>{0, -Wide(28) * k * k, -7}));
    large.add_rectangle(LLONG_MIN, 0, LLONG_MIN + 1, 1, 1);
    large.add_query(LLONG_MIN, 0, LLONG_MIN + 1, 1);
    assert(large.solve().back() == 1);

    struct Update {
        ll l, d, r, u, w;
    };
    mt19937 rng(796);
    auto coord = [&]() -> ll { return (int(rng() % 3) - 1) * k + int(rng() % 9) - 4; };
    for (int t = 0; t < 1000; ++t) {
        RectangleAddRectangleSum<Wide, ll> ds;
        vector<Update> updates;
        vector<Wide> expected;
        for (int i = 0; i < 100; ++i) {
            ll l = coord(), d = coord(), r = coord(), u = coord();
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            if (rng() & 1) {
                ll w = int(rng() % 21) - 10;
                updates.push_back({l, d, r, u, w});
                ds.add_rectangle(l, d, r, u, w);
            } else {
                ds.add_query(l, d, r, u);
                Wide sum = 0;
                for (auto a : updates) {
                    ll dx = max(0LL, min(a.r, r) - max(a.l, l));
                    ll dy = max(0LL, min(a.u, u) - max(a.d, d));
                    sum += Wide(dx) * dy * a.w;
                }
                expected.push_back(sum);
            }
        }
        assert(ds.solve() == expected);
    }
}
