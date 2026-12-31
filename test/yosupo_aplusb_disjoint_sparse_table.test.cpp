#define STANDALONE

#include <algorithm>
#include <cassert>
#include <random>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/static_range/disjoint_sparse_table.cpp"

struct Sum {
    using T = long long;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

struct Concat {
    using T = string;
    static T f(const T &a, const T &b) { return a + b; }
    static T e() { return ""; }
};

template<class Monoid>
inline void check(const vector<typename Monoid::T> &v, DisjointSparseTable<Monoid> &dst) {
    dst.build(v);
    for (int l = 0; l <= (int)v.size(); ++l) {
        auto expected = Monoid::e();
        for (int r = l; r <= (int)v.size(); ++r) {
            assert(dst.query(l, r) == expected);
            if (r < (int)v.size()) expected = Monoid::f(expected, v[r]);
        }
    }
}

struct Affine {
    using T = pair<unsigned, unsigned>;
    static T f(T x, T y) { return {y.first * x.first, y.first * x.second + y.second}; }
    static T e() { return {1, 0}; }
};

inline void check_affine() {
    mt19937 rng(3749101);
    DisjointSparseTable<Affine> table;
    for (int n : {127, 128, 129, 130, 1023, 1024, 1025, 32767, 32768, 32769,
                  65535, 65536, 65537, 131089, 37, 1}) {
        vector<Affine::T> v(n);
        for (auto &x : v) x = {rng() | 1, rng()};
        table.build(v);
        auto saved = table;
        table.build({});
        assert(table.query(0, 0) == Affine::e());
        for (int i = 0; i < 3500; ++i) {
            int l = rng() % n, r = rng() % n;
            if (i < 256) {
                if (r < l) swap(l, r);
                ++r;
            } else {
                if (i % 3 == 0) l = max(0, n - i % 64);
                r = min(n, l + i % 80);
            }
            if (!i) l = 0, r = n;
            unsigned a = 0, b = 1;
            for (int j = l; j < r; ++j) {
                a = v[j].first * a + v[j].second;
                b = v[j].first * b + v[j].second;
            }
            auto [m, c] = saved.query(l, r);
            assert(c == a && m + c == b);
        }
        table = std::move(saved);
        assert(table.query(0, 1) == v[0]);
    }
}

inline void self_check() {
    DisjointSparseTable<Sum> sum;
    DisjointSparseTable<Concat> concat;
    for (int n = 130; n >= 0; --n) {
        vector<long long> a(n);
        vector<string> b(n);
        for (int i = 0; i < n; ++i) {
            a[i] = (i * 37 % 101) - 50;
            b[i] = string(1, char('a' + i % 26));
        }
        check<Sum>(a, sum);
        check<Concat>(b, concat);
    }
}

int main() {
    self_check();
    check_affine();
}
