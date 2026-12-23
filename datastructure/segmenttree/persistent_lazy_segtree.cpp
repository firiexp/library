#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_LAZY_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_LAZY_SEGTREE_CPP

template<class M>
struct PersistentLazySegmentTree {
    using T = typename M::T;
    using L = typename M::L;

    struct Node {
        T val;
        int left, right;
    };

    struct Pending {
        int base;
        L op;
    };

    int n;
    vector<Node> node;
    vector<int> root;
    vector<vector<Pending>> pending;
    int pending_count = 0;

    explicit PersistentLazySegmentTree(int n) : n(n) {
        assert(0 <= n);
        if (n) node.push_back({M::e(), 0, 0});
        root.push_back(n ? 0 : -1);
    }

    explicit PersistentLazySegmentTree(const vector<T> &values, size_t node_count = 0) : n(values.size()) {
        reserve(max(node_count, n ? 2 * (size_t)n - 1 : 0));
        root.push_back(n ? build(0, n, values) : -1);
    }

    void reserve(size_t node_count) { node.reserve(node_count); }

    int versions() const { return root.size(); }
    int latest_version() const { return versions() - 1; }

    int size() const { return n; }

    int set(int t, int k, const T &x) {
        assert(0 <= t && t < versions() && 0 <= k && k < n);
        root.push_back(update_node<true>(root[t], k, k + 1, 0, n, x, {}));
        return latest_version();
    }

    int set(int k, const T &x) { return set(latest_version(), k, x); }

    int apply(int t, int l, int r, const L &op) {
        assert(0 <= t && t < versions() && 0 <= l && l <= r && r <= n);
        int id = root[t];
        if (l < r) id = update_node(id, l, r, 0, n, op, {});
        root.push_back(id);
        return latest_version();
    }

    int apply(int l, int r, const L &op) { return apply(latest_version(), l, r, op); }

    int copy_range(int dst, int src, int l, int r) {
        assert(0 <= dst && dst < versions() && 0 <= src && src < versions());
        assert(0 <= l && l <= r && r <= n);
        int id = root[dst];
        if (l < r && root[dst] != root[src]) {
            id = copy_node(root[dst], root[src], l, r, 0, n, {}, {});
        }
        root.push_back(id);
        return latest_version();
    }

    int copy_range(int src, int l, int r) { return copy_range(latest_version(), src, l, r); }

    T query(int t, int l, int r) const {
        assert(0 <= t && t < versions() && 0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        return query_node(root[t], l, r, 0, n, {});
    }

    T query(int l, int r) const { return query(latest_version(), l, r); }

    T all_query(int t) const {
        assert(0 <= t && t < versions());
        return n ? value(root[t]) : M::e();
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
        return search_node<true>(root[t], l, 0, n, acc, cond, {});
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
        return search_node<false>(root[t], r, 0, n, acc, cond, {});
    }

    template<class F>
    int search_left(int r, F cond) const {
        return search_left(latest_version(), r, std::move(cond));
    }

private:
    static constexpr int block = 2048;

    struct Action {
        L op = M::l();
        bool active = false;
    };

    template<bool Right, class F>
    int search_node(int id, int a, int l, int r, T& acc, F& cond, Action carry) const {
        id = descend(id, carry);
        int limit = Right ? n : 0;
        if (Right ? l < a : a < r) {
            int mid = l + (r - l) / 2;
            if (Right ? a < mid : mid < a) {
                int first = Right ? node[id].left : node[id].right;
                int result = search_node<Right>(first, a, Right ? l : mid, Right ? mid : r, acc, cond, carry);
                if (result != limit) return result;
            }
            int second = Right ? node[id].right : node[id].left;
            return search_node<Right>(second, a, Right ? mid : l, Right ? r : mid, acc, cond, carry);
        }
        auto accept = [&](const T& value) {
            T next = Right ? M::f(acc, value) : M::f(value, acc);
            if (!cond(next)) return false;
            acc = std::move(next);
            return true;
        };
        auto extend = [&](int v, const Action& action) {
            const T& value = node[v].val;
            return action.active ? accept(M::g(value, action.op)) : accept(value);
        };
        if (extend(id, carry)) return limit;
        while (r - l > 1) {
            int mid = l + (r - l) / 2;
            Action next = carry;
            int first = descend(Right ? node[id].left : node[id].right, next);
            if (extend(first, next)) {
                id = descend(Right ? node[id].right : node[id].left, carry);
                if constexpr (Right) l = mid;
                else r = mid;
            } else {
                id = first;
                carry = std::move(next);
                if constexpr (Right) r = mid;
                else l = mid;
            }
        }
        return Right ? l : r;
    }

    int make_parent(int left, int right) {
        if (left >= 0 && right >= 0) node.push_back({M::f(node[left].val, node[right].val), left, right});
        else node.push_back({M::f(value(left), value(right)), left, right});
        return node.size() - 1;
    }

    int build(int l, int r, const vector<T> &values) {
        if (r - l == 1) {
            node.push_back({values[l], 0, 0});
            return node.size() - 1;
        }
        int mid = l + (r - l) / 2;
        int left = build(l, mid, values), right = build(mid, r, values);
        return make_parent(left, right);
    }

    const Pending& deferred(int id) const {
        int i = -id - 1;
        return pending[i / block][i % block];
    }

    T value(int id) const {
        if (id >= 0) return node[id].val;
        const auto& x = deferred(id);
        return M::g(node[x.base].val, x.op);
    }

    int apply_copy(int id, const L& op) {
        if (pending_count % block == 0) {
            pending.emplace_back();
            if (pending_count) pending.back().reserve(block);
        }
        if (id >= 0) {
            pending.back().push_back({id, op});
        } else {
            const auto& x = deferred(id);
            pending.back().push_back({x.base, M::h(x.op, op)});
        }
        ++pending_count;
        return -pending_count;
    }

    int descend(int id, Action& carry) const {
        if (id >= 0) return id;
        const auto& x = deferred(id);
        carry.op = carry.active ? M::h(x.op, carry.op) : x.op;
        carry.active = true;
        return x.base;
    }

    int attach(int id, const Action& carry) {
        return carry.active ? apply_copy(id, carry.op) : id;
    }

    template<bool point = false, class X>
    int update_node(int id, int a, int b, int l, int r, const X& op, Action carry) {
        if (a <= l && r <= b) {
            if constexpr (point) {
                node.push_back({op, 0, 0});
                return node.size() - 1;
            } else return apply_copy(id, carry.active ? M::h(carry.op, op) : op);
        }
        id = descend(id, carry);
        int left = node[id].left, right = node[id].right, mid = l + (r - l) / 2;
        left = a < mid ? update_node<point>(left, a, b, l, mid, op, carry) : attach(left, carry);
        right = mid < b ? update_node<point>(right, a, b, mid, r, op, carry) : attach(right, carry);
        return make_parent(left, right);
    }

    int copy_node(int dst, int src, int a, int b, int l, int r, Action d, Action s) {
        if (dst == src && !d.active && !s.active) return dst;
        if (a <= l && r <= b) return attach(src, s);
        dst = descend(dst, d);
        src = descend(src, s);
        int dl = node[dst].left, dr = node[dst].right, mid = l + (r - l) / 2;
        int sl = node[src].left, sr = node[src].right;
        int left = a < mid ? copy_node(dl, sl, a, b, l, mid, d, s) : attach(dl, d);
        int right = mid < b ? copy_node(dr, sr, a, b, mid, r, d, s) : attach(dr, d);
        if (!d.active && left == dl && right == dr) return dst;
        return make_parent(left, right);
    }

    T query_node(int id, int a, int b, int l, int r, Action carry) const {
        for (;;) {
            id = descend(id, carry);
            if (a <= l && r <= b) return carry.active ? M::g(node[id].val, carry.op) : node[id].val;
            int mid = l + (r - l) / 2;
            if (b <= mid) {
                id = node[id].left;
                r = mid;
            } else if (mid <= a) {
                id = node[id].right;
                l = mid;
            } else {
                return M::f(query_node(node[id].left, a, b, l, mid, carry),
                            query_node(node[id].right, a, b, mid, r, carry));
            }
        }
    }
};

#endif

/**
 * @brief 区間作用と区間コピー（永続遅延セグメント木）
 */
