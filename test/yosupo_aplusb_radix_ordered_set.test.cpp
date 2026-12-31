#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/ordered_set/radix_ordered_set.cpp"

inline void check(const RadixOrderedSet& s, const vector<int>& a, int x) {
    int n = a.size();
    int l = lower_bound(a.begin(), a.end(), x) - a.begin();
    int r = upper_bound(a.begin(), a.end(), x) - a.begin();
    assert(s.size() == n);
    assert(s.empty() == a.empty());
    assert(s.order_of_key(x) == l);
    assert(s.contains(x) == (l != r));
    assert(s.next(x) == (l == n ? -1 : a[l]));
    assert(s.prev(x) == (r == 0 ? -1 : a[r - 1]));
    assert(s.find_by_order(l) == (l == n ? -1 : a[l]));
    assert(s.find_by_order(l - 1) == (l == 0 ? -1 : a[l - 1]));
}

int main() {
    mt19937 rng(727);
    const vector<int> edge{INT_MIN, -1, 0, 1, 63, 64, 65, 2047, 2048, 65535, 65536,
                           1 << 21, 1 << 26, 1 << 30, INT_MAX - 1, INT_MAX};
    for (int base : {0, 1 << 30, INT_MAX - 128}) {
        vector<int> a;
        RadixOrderedSet s;
        for (int i = 0; i < 100; ++i) {
            int x = base + i;
            bool added = s.insert(x);
            bool repeated = s.insert(x);
            assert(added && !repeated);
            a.push_back(x);
            for (int y : edge) check(s, a, y);
        }
        for (int x : edge) {
            if (x < 0) continue;
            auto it = lower_bound(a.begin(), a.end(), x);
            bool expected = it == a.end() || *it != x;
            if (expected) a.insert(it, x);
            bool added = s.insert(x);
            assert(added == expected);
            for (int y : edge) check(s, a, y);
        }
        while (!a.empty()) {
            int i = rng() % a.size(), x = a[i];
            a.erase(a.begin() + i);
            bool removed = s.erase(x);
            bool repeated = s.erase(x);
            assert(removed && !repeated);
            for (int y : edge) check(s, a, y);
        }
    }

    for (int n : {0, 1, 8, 9, 16, 17, 32, 48, 63, 64, 65, 2048, 2049}) {
        for (int start : {0, 2047, (1 << 26) - 32, INT_MAX - 2048}) {
            vector<int> a(n);
            iota(a.begin(), a.end(), int64_t(start));
            RadixOrderedSet s(a);
            for (int x : edge) check(s, a, x);
            for (int i = 0; i < n; ++i) {
                int x = start + i;
                check(s, a, x);
                assert(s.find_by_order(i) == x);
            }
            for (int i = 0; i < n; ++i) {
                int k = i & 1 ? 0 : int(a.size()) - 1, x = a[k];
                bool deleted = s.erase(x);
                assert(deleted);
                a.erase(a.begin() + k);
                check(s, a, x);
            }
            for (int x : {INT_MAX, 0, 63, 64}) {
                bool added = s.insert(x);
                assert(added);
                a.insert(lower_bound(a.begin(), a.end(), x), x);
                check(s, a, x);
            }
        }
    }
    {
        vector<int> a;
        for (int i = 0; i < 32; ++i) {
            for (int j = 0; j < 257; ++j) a.push_back((i << 26) + j * 4096);
        }
        RadixOrderedSet s(a);
        for (int i = 0; i < 32; ++i) {
            int start = i << 26;
            for (int j = 0; j < 257; ++j) {
                int x = start + j * 4096;
                bool erased = s.erase(x);
                assert(erased);
            }
            a.erase(a.begin(), a.begin() + 257);
            check(s, a, start);
            check(s, a, start + (1 << 25));
            for (int k = 0; k < int(a.size()); ++k) assert(s.find_by_order(k) == a[k]);
            assert(s.find_by_order(a.size()) == -1);
        }
    }

    {
        RadixOrderedSet a({3, 7, INT_MAX});
        RadixOrderedSet b(std::move(a));
        check(b, {3, 7, INT_MAX}, 7);
        bool added = a.insert(1);
        assert(added);
        check(a, {1}, 7);
        b = std::move(a);
        check(b, {1}, 1);
    }

    for (int mode = 0; mode < 6; ++mode) {
        auto draw = [&]() -> int {
            if (mode == 0) return rng() % 70;
            if (mode == 1) return (rng() % 4096) << 18;
            if (mode == 2) return INT_MAX - rng() % 10000;
            if (mode == 3) return rng() % (1 << 17);
            if (mode == 4) return (rng() % 2) * (1 << 30) + rng() % 513;
            return rng() & INT_MAX;
        };
        vector<int> a(512);
        for (int& x : a) x = draw();
        RadixOrderedSet s(a);
        sort(a.begin(), a.end());
        a.erase(unique(a.begin(), a.end()), a.end());
        for (int step = 0; step < 20000; ++step) {
            int x = !a.empty() && rng() % 3 == 0 ? a[rng() % a.size()] : draw();
            auto it = lower_bound(a.begin(), a.end(), x);
            bool exists = it != a.end() && *it == x;
            if (rng() & 1) {
                bool added = s.insert(x);
                assert(added == !exists);
                if (!exists) a.insert(it, x);
            } else {
                bool removed = s.erase(x);
                assert(removed == exists);
                if (exists) a.erase(it);
            }
            check(s, a, x);
            check(s, a, draw());
            check(s, a, edge[rng() % edge.size()]);
            int k = rng() % (a.size() + 1);
            assert(s.find_by_order(k) == (k == int(a.size()) ? -1 : a[k]));
        }
    }
}
