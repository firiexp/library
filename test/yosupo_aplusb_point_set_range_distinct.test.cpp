#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_statistics/point_set_range_distinct.cpp"

struct Key {
    int group, value;
    bool operator<(const Key& other) const { return group < other.group; }
};

int main() {
    vector<int> a = {1, 2, 1, 3, 1};
    PointSetRangeDistinct<int> ds(a);
    for (auto [i, x] : vector<pair<int, int>>{{0, 1}, {0, 2}, {4, 3}, {2, 2}, {1, 1}, {4, 1}}) {
        ds.set(i, x);
        a[i] = x;
        for (int l = 0; l <= 5; ++l) {
            for (int r = l; r <= 5; ++r) {
                assert(ds.count(l, r) == (int)set<int>(a.begin() + l, a.begin() + r).size());
            }
        }
    }
    assert(PointSetRangeDistinct<int>({}).count(0, 0) == 0);
    PointSetRangeDistinct<Key> keys({{2, 5}, {1, 4}, {2, 1}, {1, 4}});
    keys.set(0, {2, 3});
    assert(keys.count(0, 4) == 2);
    keys.set(0, {-1, 1});
    assert(keys.count(0, 3) == 3);
    keys.set(2, {1, 9});
    assert(keys.count(1, 4) == 1);
    auto copy = keys;
    copy.set(2, {0, -1});
    copy.set(1, {-1, 0});
    assert(copy.count(0, 4) == 3);
    assert(keys.count(1, 4) == 1);
    mt19937 rng(794);
    for (int t = 0; t < 300; ++t) {
        int n = 1 + rng() % 64;
        vector<long long> b(n);
        for (auto& x : b) x = rng() % 7;
        PointSetRangeDistinct<long long> dist(b);
        for (int q = 0; q < 500; ++q) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            int ans = dist.count(l, r);
            assert(ans == (int)set<long long>(b.begin() + l, b.begin() + r).size());
            int i = rng() % n;
            long long x = q % 3 ? ans % 9 : LLONG_MIN + 100LL * q + ans;
            dist.set(i, x);
            b[i] = x;
        }
    }
    for (int n : {511, 512, 513, 2049, 263168}) {
        vector<int> b(n);
        for (auto& x : b) x = rng() % 700;
        PointSetRangeDistinct<int> dist(b);
        for (int q = 0; q < 1000; ++q) {
            int r = q % 2 ? n : n - rng() % min(n, 2048);
            int l = r - rng() % (min(r, 2048) + 1);
            int ans = dist.count(l, r);
            assert(ans == (int)set<int>(b.begin() + l, b.begin() + r).size());
            int i = q % 3 ? n - 1 - rng() % min(n, 2048) : rng() % n;
            int x = q % 5 ? (ans + q) % 700 : b[i];
            dist.set(i, x);
            b[i] = x;
        }
        assert(dist.count(0, n) == (int)set<int>(b.begin(), b.end()).size());
    }
    int n = 1049088;
    vector<int> c(n, -1);
    for (int i = 0; i < 512; ++i) c[2048 * i] = i;
    PointSetRangeDistinct<int> large(c);
    for (int i = 0; i < 512; ++i) large.set(n - 512 + i, i);
    for (int i = 0; i <= 512; ++i) {
        assert(large.count(n - 512, n - i) == 512 - i);
        assert(large.count(2048 * i, n) == 512 + (i != 512));
    }
    for (int i = 0; i < 512; ++i) large.set(n - i - 1, -1);
    assert(large.count(0, n) == 513);
    assert(large.count(n - 513, n) == 1);
#ifdef __SIZEOF_INT128__
    vector<__int128> wide(1024);
    for (int i = 0; i < 1024; ++i) wide[i] = (__int128(i) << 64) | 1;
    PointSetRangeDistinct<__int128> wide_ds(wide);
    assert(wide_ds.count(0, 1024) == 1024);
    wide_ds.set(500, (__int128(0) << 64) | 1);
    assert(wide_ds.count(0, 1024) == 1023);
    assert(wide_ds.count(1, 1024) == 1023);
    assert(wide_ds.count(1, 501) == 500);
#endif
}
