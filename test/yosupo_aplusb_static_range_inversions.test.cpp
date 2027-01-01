#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_statistics/static_range_inversions.cpp"

template<class T>
inline void check(const vector<T>& a, const vector<pair<int, int>>& ranges) {
    vector<long long> expected;
    for (auto [l, r] : ranges) {
        long long count = 0;
        for (int i = l; i < r; ++i) {
            for (int j = i + 1; j < r; ++j) count += a[j] < a[i];
        }
        expected.push_back(count);
    }
    assert(static_range_inversions(a, ranges) == expected);
}

struct Item {
    int key;
    explicit Item(int key) : key(key) {}
    bool operator<(const Item& other) const { return key < other.key; }
};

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
        check(a, ranges);
    }
    for (int kinds : {2, 16, 17, 64, 65, 256, 257}) {
        vector<Item> items;
        vector<unsigned long long> values;
        for (int i = 0; i < 257; ++i) {
            int x = i < kinds ? i : rng() % kinds;
            items.emplace_back(x);
            values.push_back(ULLONG_MAX - x);
        }
        shuffle(items.begin(), items.end(), rng);
        shuffle(values.begin(), values.end(), rng);
        vector<pair<int, int>> ranges;
        for (int i = 0; i < 1000; ++i) {
            int l = rng() % 258, r = rng() % 258;
            ranges.emplace_back(min(l, r), max(l, r));
        }
        check(items, ranges);
        check(values, ranges);
        check(items, {{1, 200}, {0, 257}, {120, 150}});
    }
    for (int n : {511, 512, 513, 777}) {
        vector<int> x(n);
        for (int i = 0; i < n; ++i) x[i] = (n - i) / 13;
        vector<pair<int, int>> queries;
        for (int j = 0; j < 500; ++j) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            queries.emplace_back(min(l, r), max(l, r));
        }
        check(x, queries);
        shuffle(x.begin(), x.end(), rng);
        check(x, queries);
        for (int &v : x) v *= 11173;
        check(x, queries);
    }
    for (int n : {4096, 131072, 131073, 205000}) {
        vector<int> a(n), prefix(n + 1);
        vector<pair<int, int>> queries;
        int from = n == 131073 ? 0 : (n / 5) * 2, to = n == 131073 ? 0 : (n / 5) * 4;
        for (int i = 0; i < n; ++i) {
            a[i] = from <= i && i < to ? from : i ^ 1;
            prefix[i + 1] = prefix[i] + int(i && a[i] < a[i - 1]);
        }
        for (int i = 0; i < 14000; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            queries.emplace_back(min(l, r), max(l, r));
        }
        auto ans = static_range_inversions(a, queries);
        for (int i = 0; i < (int)queries.size(); ++i) {
            auto [l, r] = queries[i];
            assert(ans[i] == (l == r ? 0 : prefix[r] - prefix[l + 1]));
        }
    }
    vector<int> a(100000, 1);
    assert(static_range_inversions(a, {}).empty());
    assert(static_range_inversions(a, {{0, 100000}})[0] == 0);
    iota(a.rbegin(), a.rend(), 0);
    assert(static_range_inversions(a, {{0, 100000}})[0] == 4999950000LL);
    vector<pair<int, int>> ranges{{0, 100000}, {1, 99999}};
    for (int i = 0; i < 10000; ++i) {
        int l = rng() % 100001, r = rng() % 100001;
        ranges.emplace_back(min(l, r), max(l, r));
    }
    auto ans = static_range_inversions(a, ranges);
    for (int i = 0; i < (int)ranges.size(); ++i) {
        auto [l, r] = ranges[i];
        assert(ans[i] == 1LL * (r - l) * (r - l - 1) / 2);
    }
}
