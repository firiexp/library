#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/static_range/static_range_minimum.cpp"

template<class T>
void check(const vector<T>& a) {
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
    mt19937 rng(311);
    for (int i = 0; i < 100; ++i) {
        int l = rng() % n, r = rng() % n;
        if (r < l) swap(l, r);
        compare(l, r + 1);
    }
}

int main() {
    mt19937 rng(59);
    for (int n = 0; n <= 85; ++n) {
        vector<int> a(n);
        for (auto& x : a) x = int(rng() % 5) - 2;
        check(a);
    }
    check(vector<string>{"c", "a", "c", "b"});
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
