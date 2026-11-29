#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_DYNAMIC_LAZY_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_DYNAMIC_LAZY_SEGTREE_CPP

template<class M>
class DynamicLazySegmentTree {
public:
    using T = typename M::T;
    using L = typename M::L;

    explicit DynamicLazySegmentTree(long long n) : n(n) {
        assert(0 <= n);
        nodes.push_back({M::initial(n), M::l(), 0});
    }

    void update(long long l, long long r, const L &op) {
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

    static void apply(Node &node, const L &op) {
        node.value = M::g(node.value, op);
        node.lazy = M::h(node.lazy, op);
    }

    void update_node(Node &node, long long l, long long r, long long a, long long b, const L &op) {
        if (a <= l && r <= b) {
            apply(node, op);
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
            apply(left, node.lazy);
            apply(right, node.lazy);
            node.lazy = M::l();
        }
        if (a < mid) update_node(left, l, mid, a, b, op);
        if (mid < b) update_node(right, mid, r, a, b, op);
        node.value = M::f(left.value, right.value);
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
