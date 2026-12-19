#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_sum_leq.cpp"

mt19937_64 rng(8093);

template<class T, class Sum = long long>
void check(const vector<T>& a, int q = 100) {
    int n = a.size();
    vector<tuple<int, int, T>> queries;
    for (int i = 0; i < q; ++i) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        if (i % 7 == 0) l = 0, r = n;
        if (i % 7 == 1) r = l;
        T x = T(rng());
        if (i % 5 == 0) x = numeric_limits<T>::max();
        if (i % 5 == 1) x = numeric_limits<T>::min();
        if (i % 5 == 2) x = 0;
        if (i % 5 == 3 && n) x = a[rng() % n];
        queries.emplace_back(l, r, x);
    }

    int in = 0, out = 0;
    auto next = [&]() {
        assert(in < q);
        return queries[in++];
    };
    auto emit = [&](int count, Sum sum) {
        assert(out < in);
        auto [l, r, x] = queries[out++];
        int expected = 0;
        Sum total = 0;
        for (int i = l; i < r; ++i) {
            if (a[i] <= x) {
                ++expected;
                total += Sum(a[i]);
            }
        }
        assert(count == expected && sum == total);
    };
    static_range_sum_leq<Sum>(a, q, next, emit);
    assert(in == q && out == q);
}

int main() {
    check<int>({});
    check<int>({1, 2, 3}, 0);
    check<int>({INT_MIN, INT_MAX, INT_MIN, INT_MAX});
    check<int>({INT_MIN, INT_MAX, INT_MIN, 0});
    check<long long, __int128_t>({LLONG_MIN, LLONG_MAX, 0, LLONG_MIN, LLONG_MAX});
    check<unsigned char>({0, 1, 255, 4, 254, 0});
    for (int n : {1, 2, 15, 127, 513, 1024, 1025, 3000}) {
        for (int m : {1, 2, 3, 7, 511, 512, 513, 1024}) {
            vector<int> a(n);
            for (int i = 0; i < n; ++i) a[i] = i % m - m / 2;
            shuffle(a.begin(), a.end(), rng);
            check(a);
            for (int& x : a) x *= 2000000;
            check(a);
        }
    }
    vector<unsigned long long> a(1500);
    for (auto& x : a) x = rng();
    a[0] = 0;
    a[1] = ULLONG_MAX;
    check<unsigned long long, __int128_t>(a, 1000);
    vector<long long> b(600);
    iota(b.begin(), b.end(), -300);
    check(b, 4799);
    check(b, 4800);
}
