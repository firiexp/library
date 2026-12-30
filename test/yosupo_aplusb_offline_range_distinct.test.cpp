#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/offline_range_distinct.cpp"
#include "../datastructure/range_statistics/static_range_distinct.cpp"

template<class T>
inline void check(const vector<T>& a, const vector<pair<int, int>>& queries) {
    StaticRangeDistinct<T> online(a);
    vector<int> expected;
    for (auto [l, r] : queries) {
        int count = set<T>(a.begin() + l, a.begin() + r).size();
        assert(online.count(l, r) == count);
        expected.push_back(count);
    }
    assert(offline_range_distinct(a, queries) == expected);
    int read = 0, written = 0;
    offline_range_distinct(a, queries.size(), [&]() { return queries.at(read++); },
                           [&](int x) {
                               assert(x == expected.at(written));
                               ++written;
                           });
    assert(read == (int)queries.size() && written == read);
}

int main() {
    mt19937_64 rng(6748);
    for (int n = 0, limit = 1; n <= 7; ++n, limit *= 3) {
        vector<pair<int, int>> queries;
        for (int r = 0; r <= n; ++r) {
            for (int l = 0; l <= r; ++l) queries.emplace_back(l, r);
        }
        shuffle(queries.begin(), queries.end(), rng);
        for (int mask = 0; mask < limit; ++mask) {
            int x = mask;
            vector<int> a(n);
            for (int& v : a) {
                v = x % 3;
                x /= 3;
            }
            check(a, queries);
        }
    }

    check<string>({"ab", "a", "", "a", "ab"}, {{0, 5}, {1, 4}, {3, 3}, {0, 1}});
    check<int>({5, 4, 3, 2, 1}, {});
    check<long long>({LLONG_MIN, LLONG_MAX, -1, 0, LLONG_MIN}, {{0, 5}, {1, 5}, {0, 4}});
    for (int n : {63, 64, 65, 127, 128, 129, 1000, 8200}) {
        vector<unsigned long long> a(n);
        for (auto& x : a) x = rng() % 2 ? rng() : rng() % 17;
        vector<pair<int, int>> queries;
        for (int i = 0; i <= n; ++i) {
            queries.emplace_back(i, i);
            queries.emplace_back(i, min(i + 13, n));
        }
        for (int i = 0; i < 100; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            queries.emplace_back(l, r);
        }
        queries.emplace_back(0, n);
        shuffle(queries.begin(), queries.end(), rng);
        check(a, queries);
    }

    for (int d : {31, 32, 33, 63, 64, 65, 127, 128}) {
        vector<bool> a(3 * d);
        for (int i = 0; i < 3 * d; ++i) a[i] = i % d == 0;
        vector<pair<int, int>> q;
        for (int r = 0; r <= 3 * d; ++r) {
            for (int k : {0, 1, 2, d - 1, d, d + 1, 2 * d}) q.emplace_back(max(0, r - k), r);
        }
        check(a, q);
        a[1] = a[2 * d] = true;
        check(a, q);
    }
    int n = (1 << 18) + 529;
    for (int period : {2, 257, 65536}) {
        vector<long long> a(n);
        for (int i = 0; i < n - 1; ++i) a[i] = LLONG_MIN + (i % period);
        a.back() = LLONG_MIN + period;
        vector<pair<int, int>> q;
        for (int i = 0; i < n; ++i) {
            q.emplace_back(i, n - 1);
            q.emplace_back(i, i + rng() % (n - i + 1));
        }
        q.emplace_back(0, n);
        shuffle(q.begin(), q.end(), rng);
        auto result = offline_range_distinct(a, q);
        assert(result.size() == q.size());
        for (int i = 0; i < int(q.size()); ++i) {
            auto [l, r] = q[i];
            int extra = r == n;
            assert(result[i] == extra + min(period, r - l - extra));
        }
        offline_range_distinct(a, 0, []() { abort(); return pair<int, int>(); }, [](int) { abort(); });
    }
}
