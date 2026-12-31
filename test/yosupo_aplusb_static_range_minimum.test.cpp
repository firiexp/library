#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/static_range/static_range_minimum.cpp"

template<class T>
inline void check(const vector<T>& a) {
    int n = a.size();
    StaticRangeMinimum<T> rmq(a);
    auto compare = [&](int l, int r) {
        assert(rmq.query(l, r) == *min_element(a.begin() + l, a.begin() + r));
    };
    if (n <= 1025) {
        for (int l = 0; l < n; ++l) {
            T best = a[l];
            for (int r = l + 1; r <= n; ++r) {
                best = min(best, a[r - 1]);
                assert(rmq.query(l, r) == best);
            }
        }
        return;
    }
    for (int p : {0, n / 2, n - 72})
        for (int l = p; l < p + 72; ++l)
            for (int r = l + 1; r <= p + 72; ++r) compare(l, r);
    compare(0, n);
    for (int x : {0, n / 2, n - 400}) {
        for (int l = x; l < x + 80; ++l) {
            T best = a[l];
            for (int r = l + 1; r <= l + 320; ++r) {
                best = min(best, a[r - 1]);
                assert(rmq.query(l, r) == best);
            }
        }
    }
    mt19937 rng(311);
    for (int i = 0; i < 100; ++i) {
        int l = rng() % n, r = rng() % n;
        if (r < l) swap(l, r);
        compare(l, r + 1);
    }
}

int main() {
    for (int i = 0; i < numeric_limits<unsigned>::digits; ++i) {
        unsigned x = 1u << i;
        assert(static_range_detail::top_bit(x) == i);
        assert(static_range_detail::top_bit(x | (x - 1)) == i);
    }
    mt19937 rng(59);
    for (int n : {2, 15, 16, 17, 31, 32, 33, 1024, 1026, 32785}) {
        vector<pair<int, int>> a(n);
        for (auto &x : a) x = {rng() % 4, rng() % 53};
        check(a);
        vector<unsigned> b(n);
        for (auto &x : b) x = rng();
        check(b);
        vector<unsigned char> c(n);
        for (auto &x : c) x = rng();
        check(c);
    }
    for (int n = 0; n <= 85; ++n) {
        vector<int> a(n);
        for (auto& x : a) x = int(rng() % 5) - 2;
        check(a);
    }
    check(vector<string>{"c", "a", "c", "b"});
    vector<bool> flags(777, true);
    vector<string> words(513);
    for (int i = 0; i < 777; i += 133) flags[i] = false;
    for (auto &s : words) s = string(21, char('a' + rng() % 5));
    check(flags);
    check(words);
    StaticRangeMinimum<long long> rmq;
    for (int n : {0, 1, 7, 8, 9, 17, 18, 19, 127, 128, 129, 255, 256, 257, 511, 513, 1025}) {
        vector<long long> a(n);
        for (auto& x : a) x = LLONG_MAX - int(rng() % 29);
        check(a);
        rmq.build(a);
        auto saved = rmq;
        rmq.build({LLONG_MIN});
        assert(rmq.query(0, 1) == LLONG_MIN);
        rmq = saved;
        for (int i = 0; i < n; ++i) {
            assert(rmq[i] == a[i]);
            assert(rmq.query(i, n) == *min_element(a.begin() + i, a.end()));
        }
    }
    vector<int> slope(777);
    iota(slope.begin(), slope.end(), -300);
    check(slope);
    reverse(slope.begin(), slope.end());
    check(slope);
    check(vector<int>(513, INT_MIN));
    for (int j = 0; j < 512; ++j) {
        vector<int> a(800);
        a[j + 8] = INT_MIN;
        StaticRangeMinimum<int> rmq(a);
        for (int i = 0; i < 16; ++i) {
            for (int k : {1, 2, 3, 4, 5, 6, 7, 8, 9, 17, 18, 19, 127, 128, 129, 255, 256, 257, 512}) {
                int want = i <= j + 8 && j + 8 < i + k ? INT_MIN : 0;
                assert(rmq.query(i, i + k) == want);
            }
        }
    }
    for (int n : {262143, 262144, 262145, 262159, 262160, 262161, 524289}) {
        vector<long long> a(n);
        for (auto& x : a) x = int(rng());
        a[0] = LLONG_MAX;
        a[n - 1] = LLONG_MIN;
        check(a);
    }
    vector<int> a(300003);
    check(a);
    iota(a.begin(), a.end(), -80000);
    check(a);
    reverse(a.begin(), a.end());
    check(a);
}
