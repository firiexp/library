#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/offline_range_kth_smallest.cpp"

template<class T>
inline void check(const vector<T>& a, const vector<array<int, 3>>& queries) {
    auto result = offline_range_kth_smallest(a, queries);
    assert(result.size() == queries.size());
    int pos = 0;
    auto read = [&]() { return queries.at(pos++); };
    vector<T> streamed;
    offline_range_kth_smallest(a, queries.size(), read, [&](const T& x) { streamed.push_back(x); });
    assert(pos == int(queries.size()));
    assert(streamed == result);
    for (int i = 0; i < int(queries.size()); ++i) {
        auto [l, r, k] = queries[i];
        vector<T> v(a.begin() + l, a.begin() + r);
        sort(v.begin(), v.end());
        assert(result[i] == v[k]);
    }
}

template<class T>
inline void check_all(const vector<T>& a) {
    vector<array<int, 3>> queries;
    for (int r = a.size(); r > 0; --r) {
        for (int l = 0; l < r; ++l) {
            for (int k = 0; k < r - l; ++k) queries.push_back({l, r, k});
        }
    }
    check(a, queries);
}

int main() {
    check_all<int>({});
    check<int>({8, 1, 6, 4}, {{1, 4, 2}});
    check<int>({8, 1, 6, 4}, vector<array<int, 3>>(100, {1, 4, 1}));
    check_all<bool>({true, false, false, true});
    check_all<string>({"b", "a", "c", "a", "", "d"});
    check_all<long long>({LLONG_MAX, 0, -1, LLONG_MIN, 0, LLONG_MAX});
    for (int n = 1, count = 3; n <= 7; ++n, count *= 3) {
        vector<int> a(n);
        for (int code = 0; code < count; ++code) {
            int x = code;
            for (int& v : a) {
                v = x % 3 - 1;
                x /= 3;
            }
            check_all(a);
        }
    }
    check_all<int>({3, 2, 0, 3, 1, 2, 3, 0, 3});
    mt19937_64 rng(377);
    for (unsigned mask = 1; mask < 65536; ++mask) {
        unsigned long long x = mask * 0x1000100010001ULL;
        int k = 0;
        for (int j = 0; j < 64; ++j) if ((x >> j) & 1) {
            int pos = offline_range_kth_smallest_detail::select(x, k);
            assert(pos == j);
            ++k;
        }
    }
    for (int n : {255, 256, 257, 511, 1025}) {
        vector<int> a(n);
        for (int &x : a) x = rng() % (n / 3);
        for (int q : {5, 7, 8, 9, 15, 16, 17, 29, 100}) {
            vector<array<int, 3>> queries;
            for (int i = 0; i < q; ++i) {
                int l = rng() % n, r = l + 1 + rng() % (n - l);
                queries.push_back({l, r, int(rng() % (r - l))});
            }
            check(a, queries);
        }
    }
    for (int n : {(1 << 20) - 1, 1 << 20, (1 << 20) + 1}) {
        vector<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = i % 4;
        vector<array<int, 3>> queries;
        vector<int> expected;
        for (int i = 0; i < 33; ++i) {
            int l = i, r = n - i, k = i % 2 ? i : r - l - 1 - i;
            queries.push_back({l, r, k});
            for (int x = 0; x < 4; ++x) {
                k -= (r + 3 - x) / 4 - (l + 3 - x) / 4;
                if (k < 0) {
                    expected.push_back(x);
                    break;
                }
            }
        }
        assert(offline_range_kth_smallest(a, queries) == expected);
    }
    for (int distinct : {255, 256, 257, 511, 512, 513}) {
        vector<int> a(2 * distinct);
        for (int i = 0; i < int(a.size()); ++i) a[i] = i % distinct - 200;
        shuffle(a.begin(), a.end(), rng);
        vector<array<int, 3>> queries;
        for (int i = 0; i < int(a.size()); ++i) {
            queries.push_back({0, int(a.size()), i});
            queries.push_back({i, i + 1, 0});
        }
        check(a, queries);
        for (auto& query : queries) query = {1, distinct, int(rng() % (distinct - 1))};
        check(a, queries);
        check(a, vector<array<int, 3>>(a.size(), queries[0]));
    }
    for (int distinct : {1, 2, 3, 4, 5, 256, 257, 258}) {
        vector<int> a(1028);
        iota(a.begin(), a.begin() + distinct, 0);
        shuffle(a.begin(), a.end(), rng);
        vector<array<int, 3>> queries;
        for (int r = 1; r <= int(a.size()); ++r) {
            queries.push_back({0, r, 0});
            queries.push_back({0, r, r - 1});
        }
        check(a, queries);
    }
    for (int sign : {-1, 1}) {
        for (int count : {256, 257}) {
            int n = 8192;
            vector<int> a(n);
            for (int i = 1; i <= count; ++i) a[31 * i] = sign * i;
            vector<array<int, 3>> queries = {{0, n, 0}, {0, n, n - 1}, {0, n, n / 2}};
            for (int i = 0; i < n; ++i) {
                int l = int(rng() % (n - 100)), r = l + 1 + int(rng() % 100);
                queries.push_back({l, r, i % 2 ? 0 : r - l - 1});
            }
            check(a, queries);
        }
    }
    for (int n : {8, 31, 64, 65, 255, 256, 257, 1024, 1025, 2049}) {
        vector<unsigned long long> a(n);
        for (auto& x : a) x = rng();
        vector<array<int, 3>> queries;
        for (int q : {0, 1, 2, n - 1, n, n + 1, 2 * n}) {
            while (int(queries.size()) < q) {
                int l = rng() % n, r = rng() % n;
                if (l > r) swap(l, r);
                ++r;
                queries.push_back({l, r, int(rng() % (r - l))});
            }
            check(a, queries);
        }
    }
}
