#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_LAZY_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_LAZY_SEGTREE_CPP

template<class M>
class DynamicLazySegmentTree {
public:
    using T = typename M::T;
    using L = typename M::L;

    explicit DynamicLazySegmentTree(long long n) : n(n) {
        assert(0 <= n);
        nodes.push_back({M::initial(n), M::l(), 0});
    }

    long long size() const { return n; }

    T all_query() const { return nodes[0].value; }

    T get(long long k) const {
        if (n == 0) return M::e();
        assert(0 <= k && k < n);
        return query(k, k + 1);
    }

    template<class F>
    long long search_right(long long l, F cond) const {
        assert(0 <= l && l <= n);
        T acc = M::e();
        return search_node<true>(&nodes[0], 0, n, l, acc, cond, M::l());
    }

    template<class F>
    long long search_left(long long r, F cond) const {
        assert(0 <= r && r <= n);
        T acc = M::e();
        return search_node<false>(&nodes[0], 0, n, r, acc, cond, M::l());
    }

    void set(long long k, const T &x) {
        assert(0 <= k && k < n);
        update_node<true>(nodes[0], 0, n, k, k + 1, x);
    }

    void apply(long long l, long long r, const L &op) {
        assert(0 <= l && l <= r && r <= n);
        if (l < r) update_node(nodes[0], 0, n, l, r, op);
    }

    T query(long long l, long long r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        return query_node(nodes[0], 0, n, l, r);
    }

private:
    struct Node {
        T value;
        L lazy;
        std::size_t left;
    };

    long long n;
    std::deque<Node> nodes;

    static void apply_node(Node &node, const L &op) {
        node.value = M::g(node.value, op);
        node.lazy = M::h(node.lazy, op);
    }

    template<bool point = false, class X>
    void update_node(Node &node, long long l, long long r, long long a, long long b, const X &op) {
        if (a <= l && r <= b) {
            if constexpr (point) node = {op, M::l(), 0};
            else apply_node(node, op);
            return;
        }
        long long mid = l + (r - l) / 2;
        if (!node.left) {
            node.left = nodes.size();
            nodes.push_back({M::initial(mid - l), M::l(), 0});
            nodes.push_back({M::initial(r - mid), M::l(), 0});
        }
        Node &left = nodes[node.left], &right = nodes[node.left + 1];
        if (!(node.lazy == M::l())) {
            apply_node(left, node.lazy);
            apply_node(right, node.lazy);
            node.lazy = M::l();
        }
        if (a < mid) update_node<point>(left, l, mid, a, b, op);
        if (mid < b) update_node<point>(right, mid, r, a, b, op);
        node.value = M::f(left.value, right.value);
    }

    template<bool Right, class F>
    long long search_node(const Node *node, long long l, long long r, long long start,
                          T &acc, F &cond, const L &carry) const {
        const long long end = Right ? n : 0;
        if (Right ? r <= start : start <= l) return end;
        if (Right ? start <= l : r <= start) {
            T value = node ? node->value : M::initial(r - l);
            if (!(carry == M::l())) value = M::g(value, carry);
            T next = Right ? M::f(acc, value) : M::f(value, acc);
            if (cond(next)) {
                acc = std::move(next);
                return end;
            }
            if (r - l == 1) return Right ? l : r;
        }
        long long mid = l + (r - l) / 2;
        L down = node ? M::h(node->lazy, carry) : carry;
        const Node *left = node && node->left ? &nodes[node->left] : nullptr;
        const Node *right = node && node->left ? &nodes[node->left + 1] : nullptr;
        if constexpr (Right) {
            long long bound = search_node<Right>(left, l, mid, start, acc, cond, down);
            if (bound != end) return bound;
            return search_node<Right>(right, mid, r, start, acc, cond, down);
        } else {
            long long bound = search_node<Right>(right, mid, r, start, acc, cond, down);
            if (bound != end) return bound;
            return search_node<Right>(left, l, mid, start, acc, cond, down);
        }
    }

    T query_node(const Node &node, long long l, long long r, long long a, long long b) const {
        if (b <= l || r <= a) return M::e();
        if (a <= l && r <= b) return node.value;
        long long mid = l + (r - l) / 2;
        T value = node.left
            ? M::f(query_node(nodes[node.left], l, mid, a, b),
                   query_node(nodes[node.left + 1], mid, r, a, b))
            : M::initial(std::min(r, b) - std::max(l, a));
        return node.lazy == M::l() ? value : M::g(value, node.lazy);
    }
};

#endif

/**
 * @brief 動的遅延セグメント木
 */
