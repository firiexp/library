#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../datastructure/range_statistics/static_range_distinct.cpp"
#include "../datastructure/range_statistics/static_range_distinct.cpp"

template<class T>
inline void check(const vector<T>& a) {
    const StaticRangeDistinct<T> distinct(a);
    int n = a.size();
    for (int l = 0; l <= n; ++l) {
        set<T> seen;
        assert(distinct.count(l, l) == 0);
        for (int r = l + 1; r <= n; ++r) {
            seen.insert(a[r - 1]);
            assert(distinct.count(l, r) == (int)seen.size());
        }
    }
    mt19937 rng(n);
    for (int i = 0; i < 100; ++i) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        set<T> seen(a.begin() + l, a.begin() + r);
        assert(distinct.count(l, r) == (int)seen.size());
    }
}

struct Key {
    int value, id;
    bool operator<(const Key& other) const { return value < other.value; }
};

inline void self_check() {
    check(vector<ll>{});
    check(vector<ll>{LLONG_MIN, LLONG_MAX, LLONG_MIN, 0, -1, 1LL << 50});
    check(vector<bool>{true, false, true, true, false});
    check(vector<unsigned long long>{0, ULLONG_MAX, 1ULL << 63, 0, ULLONG_MAX});
    check(vector<string>{"", "abc", "ab", "abc", "", "a"});
    check(vector<Key>{{1, 0}, {2, 1}, {1, 2}, {3, 3}, {2, 4}});
    check(vector<Key>{{1, 0}, {1, 1}, {1, 2}});
    for (int n : {2, 3, 65, 129}) {
        for (int p : {0, n / 2, n - 2}) {
            vector<int> a(n);
            iota(a.begin(), a.end(), -n);
            a.back() = a[p];
            check(a);
            reverse(a.begin(), a.end());
            check(a);
        }
    }
    for (int n : {1, 2, 63, 64, 65, 127, 128, 129}) {
        check(vector<int>(n, 7));
        vector<int> a(n);
        iota(a.begin(), a.end(), 0);
        check(a);
        reverse(a.begin(), a.end());
        check(a);
        for (int i = 0; i < n; ++i) a[i] = i % 7;
        check(a);
    }
    mt19937 rng(158);
    for (int base : {16, 32, 64, 128, 256, 1024, 4096, 65536}) {
        for (int m : {base - 1, base, base + 1}) {
            int n = 2 * m + 67;
            vector<int> a(n);
            iota(a.begin(), a.begin() + m + 67, 0);
            iota(a.end() - m, a.end(), 0);
            shuffle(a.end() - m, a.end(), rng);
            StaticRangeDistinct<int> original(a);
            const auto q = original;
            vector<int> seen(n, -1);
            for (int i = 0; i < 321; ++i) {
                int l = rng() % m, r = n - rng() % m;
                if (i < 130) l = i % m, r = n - l;
                if (i >= 260) l = max(0, r - i + 260);
                int total = 0;
                for (int j = l; j < r; ++j) {
                    total += seen[a[j]] != i;
                    seen[a[j]] = i;
                }
                assert(q.count(l, r) == total);
            }
            assert(q.count(0, n) == n - m && q.count(n, n) == 0);
        }
    }
    for (int t = 0; t < 30; ++t) {
        vector<int> a(rng() % 750 + 300);
        for (int &x : a) x = rng() % (20 + 10 * t);
        check(a);
    }
    for (int tc = 0; tc < 2000; ++tc) {
        vector<ll> a(rng() % 61);
        for (auto& x : a) x = (int(rng() % 17) - 8) * (1LL << 40);
        auto original = a;
        check(a);
        assert(a == original);
    }
}

int main() {
    self_check();
}
