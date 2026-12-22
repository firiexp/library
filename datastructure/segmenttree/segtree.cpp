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
        if (l == n) return n;
        T val = M::e();
        l += sz;
        do {
            while (!(l & 1)) l /= 2;
            T next = M::f(val, seg[l]);
            if (!cond(next)) {
                while (l < sz) {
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
    int search_left(int r, F cond) const {
        assert(0 <= r && r <= n);
        if (r == 0) return 0;
        T val = M::e();
        r += sz;
        do {
            r--;
            while (r > 1 && (r & 1)) r /= 2;
            T next = M::f(seg[r], val);
            if (!cond(next)) {
                while (r < sz) {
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
