#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_statistics/static_range_inversions.cpp"

int main() {
    mt19937 rng(795);
    for (int t = 0; t < 500; ++t) {
        int n = t % 40;
        vector<long long> a(n);
        for (auto& x : a) x = int(rng() % 7) - 3;
        if (n >= 2) a[0] = LLONG_MAX, a[1] = LLONG_MIN;
        vector<pair<int, int>> ranges{{0, n}, {0, n}};
        for (int l = 0; l <= n; ++l) {
            for (int r = l; r <= n; ++r) ranges.emplace_back(l, r);
        }
        shuffle(ranges.begin(), ranges.end(), rng);
        vector<long long> expected;
        for (auto [l, r] : ranges) {
            long long count = 0;
            for (int i = l; i < r; ++i) {
                for (int j = i + 1; j < r; ++j) count += a[i] > a[j];
            }
            expected.push_back(count);
        }
        assert(static_range_inversions(a, ranges) == expected);
    }
    vector<int> a(100000, 1);
    assert(static_range_inversions(a, {}).empty());
    assert(static_range_inversions(a, {{0, 100000}})[0] == 0);
    iota(a.rbegin(), a.rend(), 0);
    assert(static_range_inversions(a, {{0, 100000}})[0] == 4999950000LL);
}
