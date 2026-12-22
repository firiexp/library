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
        if (a == b) return M::e();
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
        if (l == n) return n;
        thrust(l += sz);
        T val = M::e();
        do {
            while (!(l & 1)) l /= 2;
            T next = M::f(val, seg[l]);
            if (!cond(next)) {
                while (l < sz) {
                    eval(l);
                    l *= 2;
                    next = M::f(val, seg[l]);
                    if (cond(next)) {
                        val = move(next);
                        l++;
                    }
                }
                return l - sz;
            }
            val = move(next);
            l++;
        } while (l & (l - 1));
        return n;
    }

    template<class F>
    int search_left(int r, F cond) {
        assert(0 <= r && r <= n);
        if (r == 0) return 0;
        r += sz;
        thrust(r - 1);
        T val = M::e();
        do {
            r--;
            while (r > 1 && (r & 1)) r /= 2;
            T next = M::f(seg[r], val);
            if (!cond(next)) {
                while (r < sz) {
                    eval(r);
                    r = 2 * r + 1;
                    next = M::f(seg[r], val);
                    if (cond(next)) {
                        val = move(next);
                        r--;
                    }
                }
                return r + 1 - sz;
            }
            val = move(next);
        } while (r & (r - 1));
        return 0;
    }
};

#endif

/**
 * @brief 遅延セグメント木(Lazy Segment Tree)
 */
