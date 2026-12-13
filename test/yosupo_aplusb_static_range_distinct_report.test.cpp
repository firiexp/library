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
    vector<int> values(100000);
    iota(values.begin(), values.end(), 0);
    const StaticRangeDistinctReport<int> q(values);
    vector<int> count(values.size());
    q.enumerate(0, values.size(), [&](int i) { ++count[i]; });
    for (int c : count) assert(c == 1);
}
