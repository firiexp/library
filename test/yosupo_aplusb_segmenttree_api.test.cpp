#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/segmenttree/segtree.cpp"
#include "../datastructure/segmenttree/lazysegtree.cpp"
#include "../datastructure/segmenttree/dualsegtree.cpp"
#include "../datastructure/segmenttree/dynamic_segtree.cpp"
#include "../datastructure/segmenttree/dynamic_lazy_segtree.cpp"
#include "../datastructure/segmenttree/persistent_segtree.cpp"
#include "../datastructure/segmenttree/persistent_lazy_segtree.cpp"
#include "../datastructure/segmenttree/sortable_segtree.cpp"
#include "../datastructure/segmenttree/segbeats.cpp"

struct Sum {
    using T = long long;
    static T f(T x, T y) { return x + y; }
    static T e() { return 0; }
};

struct MaxAdd {
    using T = long long;
    using L = int;
    static T f(T x, T y) { return max(x, y); }
    static T e() { return LLONG_MIN; }
    static T initial(long long n) { return n ? 0 : e(); }
    static T g(T x, L a) { return x == e() ? x : x + a; }
    static L l() { return 0; }
    static L h(L a, L b) { return a + b; }
};

template<class Tree>
void boundaries(const Tree &tree) {
    auto cond = [](long long x) { return x < 10; };
    int n = tree.size();
    assert(tree.search_right(n, cond) == n && tree.search_left(0, cond) == 0);
    assert(tree.query(n, n) == MaxAdd::e());
    assert(tree.all_query() == tree.query(0, n));
}

int main() {
    mt19937 rng(749);
    for (int n = 0; n <= 20; ++n) {
        vector<long long> a(n);
        DynamicLazySegmentTree<MaxAdd> sparse(n);
        PersistentLazySegmentTree<MaxAdd> history(a);
        DualSegmentTree<Sum> dual(n);
        SegmentTreeBeats<long long> beats(a);
        assert(dual.size() == n && beats.size() == n);
        boundaries(sparse);
        boundaries(history);
        if (!n) continue;
        for (int step = 0; step < 100; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            int x = rng() % 10;
            sparse.apply(l, r, x);
            int v = history.apply(l, r, x);
            dual.apply(l, r, x);
            beats.add(l, r, x);
            for (int i = l; i < r; ++i) a[i] += x;
            int k = rng() % n;
            long long y = rng() % 7;
            sparse.set(k, y);
            int next = history.set(v, k, y);
            dual.set(k, y);
            beats.set(k, y);
            assert(history.get(v, k) == a[k] && next == v + 1);
            a[k] = y;
            for (int i = 0; i < n; ++i) {
                assert(sparse.get(i) == a[i] && history.get(i) == a[i]);
                assert(dual.get(i) == a[i] && beats.get(i) == a[i]);
            }
            boundaries(sparse);
            boundaries(history);
        }
        int branch = history.set(0, n - 1, 42);
        assert(history.all_query(branch) == 42 && history.all_query(0) == 0);
    }
    SegmentTree<Sum> plain(3);
    plain.set_raw(0, 1);
    plain.build();
    plain.set(1, 2);
    plain.add(1, 5);
    plain.add(2, 4);
    assert(plain.get(1) == 7 && plain.get(2) == 4 && plain.all_query() == 12 && plain.size() == 3);
    DualSegmentTree<Sum> dual_init(vector<long long>{10, 20, 30});
    assert(dual_init.size() == 3 && dual_init[0] == 10 && dual_init[1] == 20 && dual_init[2] == 30);
    dual_init.apply(0, 2, 5);
    assert(dual_init.get(0) == 15 && dual_init.get(1) == 25 && dual_init.get(2) == 30);
    LazySegmentTree<MaxAdd> lazy(3);
    lazy.set_raw(1, 3);
    lazy.build();
    lazy.apply(0, 3, 5);
    lazy.set(1, 4);
    assert(lazy.size() == 3 && lazy.all_query() == 4);
    SortableSegmentTree<Sum> sorted({2, 1, 3}, {1, 2, 3});
    sorted.sort_descending(0, 3);
    assert(sorted.all_query() == 6 && sorted.query(3, 3) == 0);
    DynamicSegmentTree<Sum> dyn(3);
    dyn.set(2, 4);
    assert(dyn.size() == 3 && dyn.all_query() == 4);
    PersistentSegmentTree<Sum> points(4);
    vector<int> ys{1, 3, 1, 0, 2};
    for (int y : ys) points.set(y, points.get(y) + 1);
    assert(points.size() == 4 && points.all_query() == 5 && points.all_query(0) == 0);
    for (int l = 0; l <= 5; ++l) for (int r = l; r <= 5; ++r) {
        for (int a = 0; a <= 4; ++a) for (int b = a; b <= 4; ++b) {
            int count = 0;
            for (int x = l; x < r; ++x) count += a <= ys[x] && ys[x] < b;
            assert(points.query(r, a, b) - points.query(l, a, b) == count);
        }
    }
}
