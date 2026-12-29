#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_sum_leq.cpp"

inline mt19937_64 rng(8093);

template<class T, class Sum = long long>
inline void check(const vector<T>& a, int q = 100) {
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

inline void check_cancellation() {
    vector<long long> a(512);
    for (int i = 0; i < 256; ++i) {
        a[i] = LLONG_MAX - i;
        a[511 - i] = LLONG_MIN + i;
    }
    vector<tuple<int, int, long long>> queries;
    for (int i = 0; i < 256; ++i) {
        queries.emplace_back(i, i + 1, a[i]);
        queries.emplace_back(511 - i, 512 - i, a[511 - i]);
        queries.emplace_back(i, 512 - i, LLONG_MAX);
        queries.emplace_back(i, i + 1, a[i] - 1);
    }
    int in = 0, out = 0;
    auto next = [&] { return queries.at(in++); };
    auto emit = [&](int count, long long sum) {
        auto [l, r, x] = queries.at(out++);
        if (r == l + 1) {
            assert(count == (a[l] <= x) && sum == (a[l] <= x ? a[l] : 0));
        } else {
            assert(count == r - l && sum == -(r - l) / 2);
        }
    };
    static_range_sum_leq(a, int(queries.size()), next, emit);
    assert(in == out && out == int(queries.size()));
}

int main() {
    check_cancellation();
    check<int>({});
    check<int>({1, 2, 3}, 0);
    check<int>({INT_MIN, INT_MAX, INT_MIN, INT_MAX});
    check<int>({INT_MIN, INT_MAX, INT_MIN, 0});
#if defined(__SIZEOF_INT128__)
    check<long long, __int128_t>({LLONG_MIN, LLONG_MAX, 0, LLONG_MIN, LLONG_MAX});
#endif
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
#if defined(__SIZEOF_INT128__)
    vector<unsigned long long> a(1500);
    for (auto& x : a) x = rng();
    a[0] = 0;
    a[1] = ULLONG_MAX;
    check<unsigned long long, __int128_t>(a, 1000);
    for (int n : {65, 66, 130, 2001}) {
        vector<unsigned long long> clipped(n);
        for (int i = 0; i < n; ++i) clipped[i] = i % 17;
        clipped[1] = ULLONG_MAX;
        clipped[2] = ULLONG_MAX - 1;
        check<unsigned long long, __int128_t>(clipped, 5 * n);
        vector<long long> shifted(n);
        for (int i = 0; i < n; ++i) shifted[i] = LLONG_MIN + i % 8;
        check<long long, __int128_t>(shifted);
        shifted[3] = LLONG_MAX;
        shifted[4] = LLONG_MAX - 1;
        check<long long, __int128_t>(shifted);
    }
#endif
    for (int n : {64, 65, 127, 128, 129, 255, 256, 257}) {
        for (int m : {1, 2, 5, 7, 8, 9}) {
            vector<int> v(n);
            for (int i = 0; i < n; ++i) v[i] = int(rng() % m) - 5;
            check(v, 4 * n + 1);
            for (int &x : v) x *= 100000007;
            check(v, 8 * n - 1);
        }
    }
    for (int n : {65535, 65536, 65537, 131071, 131072, 131073}) {
        vector<int> v(n, INT_MAX - 1);
        for (int i = 0; i < 10; ++i) v[i] -= i;
        v[64] = INT_MIN;
        v[n - 1] = INT_MAX;
        check(v, 33);
        vector<tuple<int, int, int>> queries;
        for (int r = 65532; r <= n; r += 65536) {
            for (int j = r; j <= min(n, r + 5); ++j) {
                for (int l : {0, 1, 64, 65, r / 2, r - 1}) {
                    queries.emplace_back(l, j, INT_MAX - 1);
                }
            }
        }
        int in = 0, out = 0;
        auto next = [&] { return queries.at(in++); };
        auto emit = [&](int count, long long sum) {
            auto [l, r, x] = queries.at(out++);
            long long expected = 0;
            int size = 0;
            for (int i = l; i < r; ++i) if (v[i] <= x) {
                expected += v[i];
                ++size;
            }
            assert(count == size && sum == expected);
        };
        static_range_sum_leq(v, int(queries.size()), next, emit);
        assert(in == out && out == int(queries.size()));
    }
    vector<long long> b(600);
    iota(b.begin(), b.end(), -300);
    check(b, 4799);
    check(b, 4800);
}
