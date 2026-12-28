#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
inline constexpr int MOD = 998244353;

#include "../math/modular/modint.cpp"
#include "../datastructure/segmenttree/range_add_range_sum_bit.cpp"

template<class T>
inline void check_all(const RangeAddRangeSumBIT<T> &bit, const vector<T> &a) {
    int n = a.size();
    assert(bit.size() == n);
    for (int i = 0; i < n; ++i) assert(bit.get(i) == a[i] && bit[i] == a[i]);
    for (int l = 0; l <= n; ++l) {
        T expected = 0;
        for (int r = l; r <= n; ++r) {
            assert(bit.sum(l, r) == expected);
            if (l == 0) assert(bit.sum(r) == expected);
            if (r < n) expected += a[r];
        }
    }
}

template<class T>
inline void run() {
    for (int n = 0; n <= 6; ++n) {
        for (int l = 0; l <= n; ++l) {
            for (int r = l; r <= n; ++r) {
                for (int slope = -3; slope <= 3; ++slope) {
                    for (int intercept = -3; intercept <= 3; ++intercept) {
                        vector<T> a(n);
                        for (int i = 0; i < n; ++i) a[i] = T(i * i - 5);
                        RangeAddRangeSumBIT<T> bit(a);
                        bit.add(l, r, T(slope), T(intercept));
                        for (int i = l; i < r; ++i) a[i] += T(slope * i + intercept);
                        check_all(bit, a);
                    }
                }
            }
        }
    }
    mt19937 rng(322);
    for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 65}) {
        vector<T> a(n);
        for (auto &x : a) x = T((int)(rng() % 2001) - 1000);
        RangeAddRangeSumBIT<T> bit(a), zero(n);
        check_all(bit, a);
        check_all(zero, vector<T>(n));
        for (int i = 0; i < n; ++i) zero.add(i, i + 1, a[i]);
        check_all(zero, a);
        for (int t = 0; t < 1000; ++t) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (t % 10 == 0) l = 0, r = n;
            T x = T((int)(rng() % 2001) - 1000);
            if (t % 3 == 0) {
                bit.add(l, r, x);
                for (int i = l; i < r; ++i) a[i] += x;
            } else if (t % 3 == 1 && n > 0) {
                int k = rng() % n;
                bit.set(k, x);
                a[k] = x;
            } else {
                T slope = T((int)(rng() % 2001) - 1000);
                bit.add(l, r, slope, x);
                for (int i = l; i < r; ++i) a[i] += slope * i + x;
            }
            if (t % 50 == 0) check_all(bit, a);
            l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            assert(bit.sum(l, r) == accumulate(a.begin() + l, a.begin() + r, T(0)));
        }
        check_all(bit, a);
    }
    int n = 200000;
    vector<T> a(n);
    for (int i = 0; i < n; ++i) a[i] = T(i % 2001 - 1000);
    RangeAddRangeSumBIT<T> bit(a);
    for (auto [l, r, slope, intercept] : vector<array<int, 4>>{
             {0, n, 17, -9}, {70000, 190000, -1000000, 123456789},
             {n - 1, n, 5, -3}, {n, n, 2, 1}}) {
        bit.add(l, r, T(slope), T(intercept));
        for (int i = l; i < r; ++i) a[i] += T(1LL * slope * i + intercept);
    }
    vector<T> prefix(n + 1);
    for (int i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + a[i];
    assert(bit.sum(n) == prefix[n]);
    for (int t = 0; t < 1000; ++t) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        assert(bit.sum(l, r) == prefix[r] - prefix[l]);
    }
}

template<class T>
inline void limits_case() {
    if constexpr (numeric_limits<T>::is_bounded) {
        T hi = numeric_limits<T>::max(), lo = numeric_limits<T>::lowest();
        RangeAddRangeSumBIT<T> last(1);
        last.add(0, 1, lo);
        assert(last.get(0) == lo && last.sum(1) == lo);
        last.add(0, 1, T(0), hi);
        assert(last.get(0) == T(-1));
        for (T sign : {T(1), T(-1)}) {
            vector<T> a(32);
            a[0] = sign * (hi - 100);
            RangeAddRangeSumBIT<T> bit(a);
            bit.add(1, 2, sign * 100);
            a[1] = sign * 100;
            check_all(bit, a);
            bit.add(1, 2, T(0), sign * -100);
            a[1] = 0;
            check_all(bit, a);
        }
    }
}

struct Integer {
    long long x;
    explicit Integer(long long v) : x(v) {}
    Integer &operator+=(Integer b) { x += b.x; return *this; }
    Integer operator+(Integer b) const { return Integer(x + b.x); }
    Integer operator-(Integer b) const { return Integer(x - b.x); }
    Integer operator*(long long k) const { return Integer(x * k); }
};

int main() {
    limits_case<int>();
    limits_case<long long>();
#ifdef __SIZEOF_INT128__
    limits_case<__int128>();
#endif
    vector<Integer> a(33, Integer(2));
    RangeAddRangeSumBIT<Integer> bit(a);
    bit.add(9, 25, Integer(2), Integer(-3));
    bit.set(24, Integer(0));
    assert(bit.get(10).x == 19 && bit.sum(9, 25).x == 465);
    run<ll>();
    run<mint>();
    run<modint<8>>();
}
