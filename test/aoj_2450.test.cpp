#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/2450"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/dynamic_tree/lazy_link_cut_tree.cpp"

struct RangeAssignMaxSubarray {
    struct S {
        int size, sum, prefix, suffix, best;
    };
    using F = optional<int>;

    static S op(S l, S r) {
        if (l.size == 0) return r;
        if (r.size == 0) return l;
        return {l.size + r.size, l.sum + r.sum,
                max(l.prefix, l.sum + r.prefix), max(r.suffix, r.sum + l.suffix),
                max({l.best, r.best, l.suffix + r.prefix})};
    }
    static S e() { return {0, 0, 0, 0, 0}; }
    static S mapping(F f, S x) {
        if (!f || x.size == 0) return x;
        int sum = *f * x.size, best = max(*f, sum);
        return {x.size, sum, best, best, best};
    }
    static F composition(F f, F g) { return f ? f : g; }
    static F id() { return nullopt; }
};

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    LazyLinkCutTree<RangeAssignMaxSubarray> tree(n);
    for (int i = 0; i < n; ++i) {
        int w;
        in.read(w);
        tree.set(i, {1, w, w, w, w});
    }
    for (int i = 1; i < n; ++i) {
        int u, v;
        in.read(u, v);
        tree.link(u - 1, v - 1);
    }
    while (q--) {
        int type, u, v, c;
        in.read(type, u, v, c);
        if (type == 1) tree.apply(u - 1, v - 1, c);
        else out.println(tree.fold(u - 1, v - 1).best);
    }
}
