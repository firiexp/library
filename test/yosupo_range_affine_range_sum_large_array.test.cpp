#define PROBLEM "https://judge.yosupo.jp/problem/range_affine_range_sum_large_array"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;
static constexpr int MOD = 998244353;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../datastructure/segmenttree/dynamic_lazy_segtree.cpp"

struct AffineSum {
    using T = array<mint, 2>;
    using L = array<mint, 2>;
    static T initial(long long len) { return {0, len}; }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L op) { return {a[0] * op[0] + a[1] * op[1], a[1]}; }
    static L h(L a, L b) { return {a[0] * b[0], a[1] * b[0] + b[1]}; }
};

int main() {
    Scanner in;
    Printer out;
    long long n;
    int q;
    in.read(n, q);
    DynamicLazySegmentTree<AffineSum> seg(n);
    while (q--) {
        int type;
        long long l, r;
        in.read(type, l, r);
        if (type == 0) {
            int b, c;
            in.read(b, c);
            seg.update(l, r, {b, c});
        } else {
            out.println(seg.query(l, r)[0].val);
        }
    }
}
