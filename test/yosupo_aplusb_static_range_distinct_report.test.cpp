#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_statistics/static_range_distinct_report.cpp"
#include "../datastructure/range_statistics/static_range_distinct_report.cpp"

void check(const vector<int>& values) {
    const StaticRangeDistinctReport<int> q(values);
    int n = values.size();
    for (int l = 0; l <= n; ++l) {
        set<int> seen;
        vector<int> expected;
        for (int r = l; r <= n; ++r) {
            if (r > l && seen.insert(values[r - 1]).second) expected.push_back(r - 1);
            vector<int> actual;
            q.enumerate(l, r, [&](int i) { actual.push_back(i); });
            sort(actual.begin(), actual.end());
            assert(actual == expected);
        }
    }
}

struct Key {
    int value;
    bool operator<(const Key& other) const { return value < other.value; }
};

void check_large(const vector<int>& values) {
    vector<Key> keys;
    keys.reserve(values.size());
    for (int x : values) keys.push_back({x});
    StaticRangeDistinctReport<Key> generic(keys);
    vector<unsigned long long> wide;
    wide.reserve(values.size());
    for (int x : values) wide.push_back((unsigned(x) * 1000000007ULL) ^ ULLONG_MAX);
    StaticRangeDistinctReport<unsigned long long> integral(wide);
    mt19937 rng(887);
    int n = values.size();
    for (int tc = 0; tc < 120; ++tc) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        if (tc < 32) l = tc, r = n - tc % 7;
        if (tc >= 32 && tc < 64) l = tc, r = l + 16 + tc % 16;
        set<int> used;
        vector<char> expected(n, 0);
        for (int i = l; i < r; ++i) if (used.insert(values[i]).second) expected[i] = 1;
        auto verify = [&](const auto& q) {
            vector<char> actual(n, 0);
            q.enumerate(l, r, [&](int i) {
                assert(l <= i && i < r && !actual[i]);
                actual[i] = 1;
            });
            assert(expected == actual);
        };
        verify(generic);
        verify(integral);
    }
}

int main() {
    check({});
    check({2, 1, 2, 1, 3});
    check({INT_MIN, INT_MAX, INT_MIN, INT_MIN, INT_MAX});
    check(vector<int>(80, 7));
    mt19937 rng(799);
    for (int tc = 0; tc < 300; ++tc) {
        vector<int> values(rng() % 51);
        int kinds = rng() % 25 + 1;
        for (auto& x : values) x = rng() % kinds;
        check(values);
    }
    vector<int> a(16393);
    for (int& x : a) x = rng() % 8000;
    check_large(a);
    for (int i = 0; i < int(a.size()); ++i) a[i] = i / 256;
    check_large(a);
    for (int i = 0; i < int(a.size()); ++i) a[i] = i % 341 == 0 ? i : INT_MIN;
    check_large(a);
    reverse(a.begin(), a.end());
    check_large(a);
    vector<int> values(100000);
    iota(values.begin(), values.end(), 0);
    const StaticRangeDistinctReport<int> q(values);
    vector<int> count(values.size());
    q.enumerate(0, values.size(), [&](int i) { ++count[i]; });
    for (int c : count) assert(c == 1);
}
