#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_subtree_sum"

#include <cassert>
#include <utility>
#include <limits>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/path/hld.cpp"
#include "../datastructure/segmenttree/segtree.cpp"

struct SumMonoid {
    using T = ll;
    static T f(T a, T b) { return a + b; }
    static T e() { return 0; }
};

int main() {
    Scanner sc;
    Printer pr;

    int n, q;
    sc.read(n, q);
    vector<ll> a(n);
    for (auto &&x : a) sc.read(x);

    HeavyLightDecomposition hld(n);
    for (int v = 1; v < n; ++v) {
        int p;
        sc.read(p);
        hld.add_edge(p, v);
    }
    hld.build({n - 1});

    SegmentTree<SumMonoid> seg(n);
    for (int v = 0; v < n; ++v) seg.set_raw(hld.id[v], a[v]);
    seg.build();

    for (int i = 0; i < q; ++i) {
        int t, v;
        sc.read(t, v);
        if (t == 0) {
            ll x;
            sc.read(x);
            int p = hld.id[v];
            seg.set(p, seg[p] + x);
        } else {
            ll sum = 0;
            hld.rerooted_subtree(v, 0, [&](int l, int r) { sum += seg.query(l, r); });
            pr.puts(sum);
        }
    }
    return 0;
}
