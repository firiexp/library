#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SEGTREE_CPP

#include "../internal/segment_range.cpp"

template<class M>
struct SegmentTree {
    using T = typename M::T;
    int sz, n;
    vector<T> seg;

    explicit SegmentTree(int n)
        : sz(segment_tree_detail::capacity(n)), n(n), seg(2 * sz, M::e()) {}

    explicit SegmentTree(const vector<T> &values)
        : sz(segment_tree_detail::capacity(values.size())), n(values.size()) {
        const T identity = M::e();
        if (sz == 1) {
            seg = {identity, n ? values.front() : identity};
            return;
        }
        seg.reserve(2 * sz);
        seg.resize(sz, identity);
        seg.insert(seg.end(), values.begin(), values.end());
        seg.resize(2 * sz, identity);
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

    void set(int k, const T &x) {
        assert(0 <= k && k < n);
        k += sz;
        seg[k] = x;
        for (size_t i = size_t(k) / 2; i; i /= 2)
            seg[i] = M::f(seg[2 * i], seg[2 * i + 1]);
    }

    void add(int k, const T &x) {
        assert(0 <= k && k < n);
        set(k, M::f(seg[k + sz], x));
    }

    T all_query() const { return seg[1]; }

    T query(int a, int b) const {
        assert(0 <= a && a <= b && b <= n);
        int len = b - a;
        if (len <= 1) return len ? seg[a + sz] : M::e();
        a += sz;
        b += sz;
        if (len == 2) return M::f(seg[a], seg[a + 1]);
        return segment_tree_detail::Range(a, b).fold<M>(seg);
    }

    template<class F>
    int search_right(int l, F cond) const {
        assert(0 <= l && l <= n);
        return segment_tree_detail::boundary<true, M>(seg, sz, n, l, cond, 0, [](int) {});
    }

    template<class F>
    int search_left(int r, F cond) const {
        assert(0 <= r && r <= n);
        return segment_tree_detail::boundary<false, M>(seg, sz, n, r, cond, 0, [](int) {});
    }

    T get(int k) const {
        assert(0 <= k && k < n);
        return seg[k + sz];
    }

    T operator[](int k) const { return get(k); }
};

#endif

/**
 * @brief セグメント木
 */
