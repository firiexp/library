#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/static_range/sparsetable.cpp"

struct Min {
    using T = int;
    static T f(T a, T b) { return min(a, b); }
};

struct Max {
    using T = int;
    static T f(T a, T b) { return max(a, b); }
};

struct Gcd {
    using T = int;
    static T f(T a, T b) { return gcd(a, b); }
};

template<class F>
inline void check() {
    mt19937 rng(202);
    vector<int> sizes;
    for (int n = 0; n <= 129; ++n) sizes.push_back(n);
    for (int n : {255, 256, 257, 1, 0, 17, 0}) sizes.push_back(n);
    SparseTable<F> table;
    for (int n : sizes) {
        vector<int> a(n);
        for (auto &x : a) x = rng() % 1000;
        table.build(a);
        const auto &view = table;
        for (int l = 0; l < n; ++l) {
            int value = a[l];
            for (int r = l + 1; r <= n; ++r) {
                value = F::f(value, a[r - 1]);
                assert(view.query(l, r) == value);
            }
        }
    }
}

template<bool Left>
struct ArgMin {
    using T = pair<int, int>;
    static T f(T a, T b) {
        if (a.first == b.first) return Left ? a : b;
        return a.first < b.first ? a : b;
    }
};

inline void check_order() {
    using Entry = pair<int, int>;
    mt19937 rng(1481);
    SparseTable<ArgMin<true>> left;
    SparseTable<ArgMin<false>> right;
    for (int n : {16383, 16384, 16385, 32767, 32768, 65535, 65536, 65537, 131073, 1}) {
        vector<Entry> v(n);
        for (int i = 0; i < n; ++i) v[i] = {int(rng() % 521), i};
        left.build(v);
        right.build(v);
        auto snapshot = left;
        left.build({});
        auto check_range = [&](int l, int r) {
            auto first = v[l], last = v[l];
            for (int i = l + 1; i < r; ++i) {
                if (v[i].first < first.first) first = v[i];
                if (v[i].first <= last.first) last = v[i];
            }
            assert(snapshot.query(l, r) == first);
            assert(right.query(l, r) == last);
        };
        check_range(0, n);
        for (int k = 1; k <= n; k *= 2) {
            for (int d : {-1, 0, 1}) {
                int w = k + d;
                if (w <= 0 || w > n) continue;
                for (int i = 0; i < 32 && i <= n - w; ++i) {
                    check_range(i, i + w);
                    check_range(n - w - i, n - i);
                }
            }
        }
        for (int j = 0; j < 300; ++j) {
            int l = rng() % n;
            check_range(l, l + 1 + rng() % (n - l));
        }
        left = snapshot;
        assert(left.query(0, n) == snapshot.query(0, n));
    }
}

int main() {
    check_order();
    check<Min>();
    check<Max>();
    check<Gcd>();
}
