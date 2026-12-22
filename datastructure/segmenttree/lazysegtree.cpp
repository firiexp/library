#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_LAZYSEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_LAZYSEGTREE_CPP

#include "../internal/segment_range.cpp"

template<class M>
struct LazySegmentTree {
    using T = typename M::T;
    using L = typename M::L;
    int sz, n, pending_height = 0;
    vector<T> seg;
    vector<L> lazy;

    explicit LazySegmentTree(int n)
        : sz(segment_tree_detail::capacity(n)), n(n), seg(2 * sz, M::e()), lazy(sz > 1 ? sz : 0, M::l()) {}

    explicit LazySegmentTree(const vector<T> &values)
        : sz(segment_tree_detail::capacity(values.size())), n(values.size()),
          seg(2 * sz, M::e()), lazy(sz > 1 ? sz : 0, M::l()) {
        for (int i = 0; i < n; ++i) seg[i + sz] = values[i];
        build();
    }

    int size() const { return n; }

    void set_raw(int k, const T &x) {
        assert(0 <= k && k < n);
        seg[k + sz] = x;
    }

    void build() {
        for (int i = sz - 1; i > 0; --i) seg[i] = M::f(seg[2 * i], seg[2 * i + 1]);
    }

    void apply_node(int k, const L &x) {
        seg[k] = M::g(seg[k], x);
        if (k < sz) lazy[k] = M::h(lazy[k], x);
    }

    void eval(int k) {
        if (lazy[k] == M::l()) return;
        apply_node(2 * k, lazy[k]);
        apply_node(2 * k + 1, lazy[k]);
        lazy[k] = M::l();
    }

    void thrust(int k) {
        for (int i = pending_height; i; --i) eval(unsigned(k) >> i);
    }

    void recalc(int k) {
        for (unsigned i = unsigned(k) / 2; i; i /= 2)
            seg[i] = M::f(seg[2 * i], seg[2 * i + 1]);
    }

    void set(int a, const T &x) {
        assert(0 <= a && a < n);
        thrust(a += sz);
        seg[a] = x;
        recalc(a);
    }

    void apply(int a, int b, const L &x) {
        assert(0 <= a && a <= b && b <= n);
        if (a == b) return;
        if (b - a == sz) {
            pending_height = segment_tree_detail::highest(sz);
            apply_node(1, x);
            return;
        }
        if (b - a == 1) {
            thrust(a += sz);
            seg[a] = M::g(seg[a], x);
            return recalc(a);
        }
        a += sz;
        b += sz;
        segment_tree_detail::Range range(a, b);
        auto [ha, hb] = range.push(pending_height, [&](int k) { eval(k); });
        range.visit(pending_height, [&](int k) { apply_node(k, x); });
        for (int i = hb + 1; i <= range.split; ++i) {
            int k = unsigned(b - 1) >> i;
            seg[k] = M::f(seg[k * 2], seg[k * 2 + 1]);
        }
        recalc(unsigned(a) >> ha);
    }

    T all_query() const { return seg[1]; }

    T get(int k) {
        assert(0 <= k && k < n);
        k += sz;
        thrust(k);
        return seg[k];
    }

    T operator[](int k) { return get(k); }

    T query(int a, int b) {
        assert(0 <= a && a <= b && b <= n);
        if (b - a <= 1) return a == b ? M::e() : get(a);
        if (b - a == n) return seg[1];
        a += sz;
        b += sz;
        segment_tree_detail::Range range(a, b);
        if (pending_height) range.push(pending_height, [&](int k) { eval(k); });
        return range.fold<M>(seg);
    }

    template<class F>
    int search_right(int l, F cond) {
        assert(0 <= l && l <= n);
        return segment_tree_detail::boundary<true, M>(seg, sz, n, l, cond, pending_height, [&](int k) { eval(k); });
    }

    template<class F>
    int search_left(int r, F cond) {
        assert(0 <= r && r <= n);
        return segment_tree_detail::boundary<false, M>(seg, sz, n, r, cond, pending_height, [&](int k) { eval(k); });
    }
};

#endif

/**
 * @brief 遅延セグメント木(Lazy Segment Tree)
 */
