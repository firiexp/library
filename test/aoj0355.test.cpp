#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=0355"

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../string/rolling_hash/rolling_hash.cpp"
#include "../datastructure/segmenttree/lazysegtree.cpp"

using H1 = RollingHash<1000000861>;
using H2 = RollingHash<1000000933>;

struct Monoid {
    using T = array<long long, 3>;
    using L = char;
    static inline H1::Repeat h1{0};
    static inline H2::Repeat h2{0};
    static T e() { return {0, 0, 0}; }
    static L l() { return 0; }
    static T f(T a, T b) {
        return {H1::concat(a[0], b[0], b[2]), H2::concat(a[1], b[1], b[2]), a[2] + b[2]};
    }
    static T g(T a, L c) {
        if (!c) return a;
        return {h1.get(c, a[2]), h2.get(c, a[2]), a[2]};
    }
    static L h(L a, L b) { return b ? b : a; }
};

int main() {
    static Scanner sc;
    static Printer pr;
    int n, q;
    string s;
    sc.read(n, s, q);
    Monoid::h1 = H1::Repeat(n);
    Monoid::h2 = H2::Repeat(n);
    H1::reserve_powers(n);
    H2::reserve_powers(n);
    LazySegmentTree<Monoid> seg(n);
    for (int i = 0; i < n; ++i) seg.set_raw(i, {s[i], s[i], 1});
    seg.build();
    while (q--) {
        string op;
        int a, b;
        sc.read(op, a, b);
        --a;
        if (op == "set") {
            char c;
            sc.read(c);
            seg.apply(a, b, c);
            continue;
        }
        int c, d;
        sc.read(c, d);
        --c;
        int len = min(b - a, d - c);
        if (a != c) {
            auto x = seg.get(a), y = seg.get(c);
            if (x != y) {
                pr.puts(x < y ? 's' : 't');
                continue;
            }
            if (len > 1 && seg.query(a, a + len) != seg.query(c, c + len)) {
                int low = 1, high = len;
                while (high - low > 1) {
                    int mid = low + (high - low) / 2;
                    if (seg.query(a, a + mid) == seg.query(c, c + mid)) low = mid;
                    else high = mid;
                }
                pr.puts(seg.get(a + low) < seg.get(c + low) ? 's' : 't');
                continue;
            }
        }
        pr.puts(b - a == d - c ? 'e' : b - a < d - c ? 's' : 't');
    }
}
