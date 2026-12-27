#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/2450"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/dynamic_tree/lazy_link_cut_tree.cpp"

struct RangeAssignMaxSubarray {
    struct T {
        int size, sum, prefix, suffix, best;
    };
    using L = optional<int>;

    static T f(T l, T r) {
        if (l.size == 0) return r;
        if (r.size == 0) return l;
        return {l.size + r.size, l.sum + r.sum,
                max(l.prefix, l.sum + r.prefix), max(r.suffix, r.sum + l.suffix),
                max({l.best, r.best, l.suffix + r.prefix})};
    }
    static T e() { return {0, 0, 0, 0, 0}; }
    static T g(T x, L act) {
        if (!act || x.size == 0) return x;
        int sum = *act * x.size, best = max(*act, sum);
        return {x.size, sum, best, best, best};
    }
    static L h(L old_act, L new_act) { return new_act ? new_act : old_act; }
    static L l() { return nullopt; }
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
        else out.puts(tree.fold(u - 1, v - 1).best);
    }
}
