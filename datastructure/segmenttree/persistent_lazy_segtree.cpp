#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_LAZY_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_LAZY_SEGTREE_CPP

template<class M>
struct PersistentLazySegmentTree {
    using T = typename M::T;
    using L = typename M::L;

    struct Node {
        T val;
        L lazy;
        int left;
        unsigned right : 31;
        bool has_lazy : 1;
    };

    int n;
    vector<Node> node;
    vector<int> root;

    explicit PersistentLazySegmentTree(int n) : n(n) {
        assert(0 <= n);
        if (n) node.push_back({M::e(), M::l(), 0, 0, false});
        root.push_back(n ? 0 : -1);
    }

    explicit PersistentLazySegmentTree(const vector<T> &values, size_t node_count = 0) : n(values.size()) {
        node.reserve(max(node_count, n ? 2 * (size_t)n - 1 : 0));
        root.push_back(n ? build(0, n, values) : -1);
    }

    void reserve(size_t node_count) { node.reserve(node_count); }

    int versions() const { return root.size(); }
    int latest_version() const { return versions() - 1; }

    int size() const { return n; }

    int set(int t, int k, const T &x) {
        assert(0 <= t && t < versions() && 0 <= k && k < n);
        root.push_back(update_node<true>(root[t], k, k + 1, 0, n, x, M::l(), false));
        return latest_version();
    }

    int set(int k, const T &x) { return set(latest_version(), k, x); }

    int apply(int t, int l, int r, const L &op) {
        assert(0 <= t && t < versions() && 0 <= l && l <= r && r <= n);
        int id = root[t];
        if (l < r) id = update_node(id, l, r, 0, n, op, M::l(), false);
        root.push_back(id);
        return latest_version();
    }

    int apply(int l, int r, const L &op) { return apply(latest_version(), l, r, op); }

    int copy_range(int dst, int src, int l, int r) {
        assert(0 <= dst && dst < versions() && 0 <= src && src < versions());
        assert(0 <= l && l <= r && r <= n);
        int id = root[dst];
        if (l < r && root[dst] != root[src]) {
            id = copy_node(root[dst], root[src], l, r, 0, n, M::l(), false, M::l(), false);
        }
        root.push_back(id);
        return latest_version();
    }

    int copy_range(int src, int l, int r) { return copy_range(latest_version(), src, l, r); }

    T query(int t, int l, int r) const {
        assert(0 <= t && t < versions() && 0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        return query_node(root[t], l, r, 0, n, M::l(), false);
    }

    T query(int l, int r) const { return query(latest_version(), l, r); }

    T all_query(int t) const {
        assert(0 <= t && t < versions());
        return n ? node[root[t]].val : M::e();
    }
    T all_query() const { return all_query(latest_version()); }

    T get(int t, int k) const {
        assert(0 <= t && t < versions());
        if (n == 0) return M::e();
        assert(0 <= k && k < n);
        return query(t, k, k + 1);
    }
    T get(int k) const { return get(latest_version(), k); }

    template<class F>
    int search_right(int t, int l, F cond) const {
        assert(0 <= t && t < versions() && 0 <= l && l <= n);
        if (l == n) return n;
        T acc = M::e();
        return search_right_node(root[t], l, 0, n, acc, cond, M::l(), false);
    }

    template<class F>
    int search_right(int l, F cond) const {
        return search_right(latest_version(), l, std::move(cond));
    }

    template<class F>
    int search_left(int t, int r, F cond) const {
        assert(0 <= t && t < versions() && 0 <= r && r <= n);
        if (r == 0) return 0;
        T acc = M::e();
        return search_left_node(root[t], r, 0, n, acc, cond, M::l(), false);
    }

    template<class F>
    int search_left(int r, F cond) const {
        return search_left(latest_version(), r, std::move(cond));
    }

private:
    template<class F>
    int search_right_node(int id, int a, int l, int r, T &acc, F &cond,
                          const L &carry, bool has_carry) const {
        if (r <= a) return n;
        if (a <= l) {
            T next = M::f(acc, has_carry ? M::g(node[id].val, carry) : node[id].val);
            if (cond(next)) {
                acc = std::move(next);
                return n;
            }
            if (r - l == 1) return l;
        }
        auto [next, has_next] = descend(id, carry, has_carry);
        int mid = l + (r - l) / 2;
        int result = search_right_node(node[id].left, a, l, mid, acc, cond, next, has_next);
        if (result != n) return result;
        return search_right_node(node[id].right, a, mid, r, acc, cond, next, has_next);
    }

    template<class F>
    int search_left_node(int id, int a, int l, int r, T &acc, F &cond,
                         const L &carry, bool has_carry) const {
        if (a <= l) return 0;
        if (r <= a) {
            T next = M::f(has_carry ? M::g(node[id].val, carry) : node[id].val, acc);
            if (cond(next)) {
                acc = std::move(next);
                return 0;
            }
            if (r - l == 1) return r;
        }
        auto [next, has_next] = descend(id, carry, has_carry);
        int mid = l + (r - l) / 2;
        int result = search_left_node(node[id].right, a, mid, r, acc, cond, next, has_next);
        if (result != 0) return result;
        return search_left_node(node[id].left, a, l, mid, acc, cond, next, has_next);
    }

    int make_parent(int left, int right) {
        node.push_back({M::f(node[left].val, node[right].val), M::l(), left, unsigned(right), false});
        return node.size() - 1;
    }

    int build(int l, int r, const vector<T> &values) {
        if (r - l == 1) {
            node.push_back({values[l], M::l(), -1, 0, false});
            return node.size() - 1;
        }
        int mid = l + (r - l) / 2;
        int left = build(l, mid, values), right = build(mid, r, values);
        return make_parent(left, right);
    }

    int apply_copy(int id, const L &op) {
        Node copy = node[id];
        copy.val = M::g(copy.val, op);
        copy.lazy = copy.has_lazy ? M::h(copy.lazy, op) : op;
        copy.has_lazy = true;
        node.push_back(std::move(copy));
        return node.size() - 1;
    }

    pair<L, bool> descend(int id, const L &carry, bool has_carry) const {
        if (!has_carry) return {node[id].lazy, node[id].has_lazy};
        return {node[id].has_lazy ? M::h(node[id].lazy, carry) : carry, true};
    }

    template<bool point = false, class X>
    int update_node(int id, int a, int b, int l, int r, const X &op, const L &carry, bool has_carry) {
        if (b <= l || r <= a) return has_carry ? apply_copy(id, carry) : id;
        if (a <= l && r <= b) {
            if constexpr (point) {
                node.push_back({op, M::l(), -1, 0, false});
                return node.size() - 1;
            } else return apply_copy(id, has_carry ? M::h(carry, op) : op);
        }
        auto [next, has_next] = descend(id, carry, has_carry);
        int left = node[id].left, right = node[id].right, mid = l + (r - l) / 2;
        left = update_node<point>(left, a, b, l, mid, op, next, has_next);
        right = update_node<point>(right, a, b, mid, r, op, next, has_next);
        return make_parent(left, right);
    }

    int copy_node(int dst, int src, int a, int b, int l, int r,
                  const L &dst_carry, bool has_dst, const L &src_carry, bool has_src) {
        if (dst == src && !has_dst && !has_src) return dst;
        if (b <= l || r <= a) return has_dst ? apply_copy(dst, dst_carry) : dst;
        if (a <= l && r <= b) return has_src ? apply_copy(src, src_carry) : src;
        auto [dst_next, dst_has_next] = descend(dst, dst_carry, has_dst);
        auto [src_next, src_has_next] = descend(src, src_carry, has_src);
        int dl = node[dst].left, dr = node[dst].right;
        int sl = node[src].left, sr = node[src].right, mid = l + (r - l) / 2;
        int left = copy_node(dl, sl, a, b, l, mid, dst_next, dst_has_next, src_next, src_has_next);
        int right = copy_node(dr, sr, a, b, mid, r, dst_next, dst_has_next, src_next, src_has_next);
        if (!has_dst && !node[dst].has_lazy && left == dl && right == dr) return dst;
        return make_parent(left, right);
    }

    T query_node(int id, int a, int b, int l, int r, const L &carry, bool has_carry) const {
        if (b <= l || r <= a) return M::e();
        if (a <= l && r <= b) return has_carry ? M::g(node[id].val, carry) : node[id].val;
        auto [next, has_next] = descend(id, carry, has_carry);
        int mid = l + (r - l) / 2;
        return M::f(query_node(node[id].left, a, b, l, mid, next, has_next),
                    query_node(node[id].right, a, b, mid, r, next, has_next));
    }
};

#endif

/**
 * @brief 区間作用と区間コピー（永続遅延セグメント木）
 */
