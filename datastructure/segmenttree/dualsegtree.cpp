#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DUALSEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DUALSEGTREE_CPP

#include "../internal/segment_range.cpp"

template<class M>
struct DualSegmentTree {
    using T = typename M::T;
    int n, sz, pending_height = 0;
    vector<T> lazy;

    explicit DualSegmentTree(int n)
        : n(n), sz(segment_tree_detail::capacity(n)), lazy(2 * sz, M::e()) {}

    explicit DualSegmentTree(const vector<T> &values)
        : n(values.size()), sz(segment_tree_detail::capacity(values.size())), lazy(2 * sz, M::e()) {
        for (int i = 0; i < n; ++i) lazy[i + sz] = values[i];
    }

    void eval(int k) {
        if (lazy[k] == M::e()) return;
        lazy[2 * k] = M::f(lazy[2 * k], lazy[k]);
        lazy[2 * k + 1] = M::f(lazy[2 * k + 1], lazy[k]);
        lazy[k] = M::e();
    }

    void thrust(int k) {
        for (int i = pending_height; i; --i) eval(unsigned(k) >> i);
    }

    int size() const { return n; }

    void set(int k, const T &x) {
        assert(0 <= k && k < n);
        thrust(k += sz);
        lazy[k] = x;
    }

    void apply(int a, int b, const T &x) {
        assert(0 <= a && a <= b && b <= n);
        if (a == b) return;
        if (b - a == sz) {
            pending_height = segment_tree_detail::highest(sz);
            lazy[1] = M::f(lazy[1], x);
            return;
        }
        if (b - a == 1) {
            thrust(a += sz);
            lazy[a] = M::f(lazy[a], x);
            return;
        }
        a += sz;
        b += sz;
        segment_tree_detail::Range range(a, b);
        range.push(pending_height, [&](int k) { eval(k); });
        range.visit(pending_height, [&](int k) { lazy[k] = M::f(lazy[k], x); });
    }

    T operator[](int k) { return get(k); }
    T get(int k) {
        assert(0 <= k && k < n);
        thrust(k += sz);
        return lazy[k];
    }
};

#endif

/**
 * @brief 双対セグメント木（区間作用と点取得）
 */
