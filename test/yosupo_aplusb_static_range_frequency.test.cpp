#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/range_statistics/static_range_frequency.cpp"

inline mt19937_64 rng(112358);

template<class T>
inline void check(const vector<T>& a) {
    StaticRangeFrequency<T> f(a);
    int n = a.size();
    auto test = [&](int l, int r, T x) {
        assert(f.freq(l, r, x) == count(a.begin() + l, a.begin() + r, x));
    };
    if (n <= 20) {
        for (int r = 0; r <= n; ++r) {
            for (int l = 0; l <= r; ++l) {
                for (T x : a) test(l, r, x);
                test(l, r, 0);
                test(l, r, numeric_limits<T>::min());
                test(l, r, numeric_limits<T>::max());
            }
        }
        return;
    }
    for (int i = 0; i < n; ++i) test(i, i + 1, a[i]);
    for (int i = 0; i < 800; ++i) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        T x = a[rng() % n];
        test(l, r, x);
        test(l, n, x);
        test(l, r, T(rng()));
    }
}

int main() {
    check<int>({});
    check<int>({1});
    check<int>({INT_MAX, INT_MIN, INT_MIN});
    check<long long>({LLONG_MIN, -1, 0, LLONG_MAX, LLONG_MIN});
    check<unsigned char>({0, 1, 255, 254, 2, 1, 0, 80, 80});
    for (int n : {8, 9, 20, 63, 64, 65, 127, 128, 129, 1023, 1024, 1025, 4096}) {
        for (int m : {1, 2, 3, 17, 63, 64, 65, 200, 1000000}) {
            vector<int> a(n);
            for (int& x : a) x = int(rng() % m) - m / 2;
            check(a);
            sort(a.begin(), a.end());
            check(a);
        }
    }
    check<int>({7, -7, 7, -7, -7});
    for (int n : {16383, 16384, 16385, 32768}) {
        vector<short> v(n);
        for (int i = 0; i < n; ++i) v[i] = i / 29;
        check(v);
        shuffle(v.begin(), v.end(), rng);
        check(v);
    }
    for (int bits : {9, 10, 11, 14, 15, 16}) {
        int step = 1 << bits, n = 16 * step;
        vector<int> v(n, 0);
        for (int i = 0; i < 16; ++i) {
            v[step * i + step - 1] = 1;
            if (i % 2 == 0) v[step * i] = 1;
            v[step * i + 2] = v[step * i + 3] = 2;
            if (i % 5 == 0) v[step * i + 4] = v[step * i + 5] = 2;
        }
        StaticRangeFrequency<int> f(v);
        for (int x : {0, 1, 2, 3}) {
            int total = 0;
            for (int r = 0; r <= n; ++r) {
                if (r) total += v[r - 1] == x;
                assert(f.freq(0, r, x) == total);
            }
        }
    }
    vector<unsigned long long> a(4096);
    for (int i = 0; i < 4096; ++i) a[i] = (unsigned long long)i << 58;
    check(a);
    for (int i = 0; i < 4096; ++i) a[i] = (unsigned long long)(i / 32) << 57;
    check(a);
    shuffle(a.begin(), a.end(), rng);
    check(a);
}
