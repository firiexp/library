#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_LAZY_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_LAZY_SEGTREE_CPP

#include "lazysegtree.cpp"

template<class M>
class DynamicLazySegmentTree {
public:
    using T = typename M::T;
    using L = typename M::L;

    explicit DynamicLazySegmentTree(long long n) : n(n) {
        assert(0 <= n);
        nodes.push_back({M::initial(n), M::l()});
    }

    long long size() const { return n; }

    T all_query() const { return dense ? dense->all_query() : nodes[0].value; }

    T get(long long k) const {
        if (n == 0) return M::e();
        assert(0 <= k && k < n);
        return query(k, k + 1);
    }

    template<class F>
    long long search_right(long long l, F cond) const {
        assert(0 <= l && l <= n);
        if (dense) return dense->search_right(l, std::ref(cond));
        T acc = M::e();
        return search_node<true>(nodes[0], 0, n, l, acc, cond, M::l());
    }

    template<class F>
    long long search_left(long long r, F cond) const {
        assert(0 <= r && r <= n);
        if (dense) return dense->search_left(r, std::ref(cond));
        T acc = M::e();
        return search_node<false>(nodes[0], 0, n, r, acc, cond, M::l());
    }

    void set(long long k, const T &x) {
        assert(0 <= k && k < n);
        prepare();
        if (dense) return dense->set(k, x);
        update_node<true>(nodes[0], 0, n, k, k + 1, x);
    }

    void apply(long long l, long long r, const L &op) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        prepare();
        if (dense) return dense->apply(l, r, op);
        update_node(nodes[0], 0, n, l, r, op);
    }

    T query(long long l, long long r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        if (dense) return dense->query(l, r);
        return query_node(nodes[0], 0, n, l, r);
    }

private:
    struct Node {
        T value;
        L lazy;
        long long mid = 0;
        std::size_t left = 0;
    };

    long long n;
    std::vector<Node> nodes;
    mutable std::optional<LazySegmentTree<M>> dense;

    void materialize(Node &node, long long l, long long r) {
        if (!node.mid) {
            T x = r - l == 1 ? node.value : M::g(M::initial(1), node.lazy);
            std::fill_n(dense->seg.begin() + dense->sz + l, r - l, x);
            return;
        }
        push(node);
        materialize(nodes[node.left], l, node.mid);
        materialize(nodes[node.left + 1], node.mid, r);
    }

    void prepare() {
        if (dense || nodes.capacity() - nodes.size() >= 4) return;
        auto count = std::max(std::size_t(8), nodes.size() * 2);
        if (n <= std::numeric_limits<int>::max() / 4 + 1) {
            std::size_t sz = segment_tree_detail::capacity(n);
            if (sz <= count * sizeof(Node) / (2 * sizeof(T) + sizeof(L))) {
                dense.emplace(int(n));
                materialize(nodes[0], 0, n);
                dense->build();
                std::vector<Node>().swap(nodes);
                return;
            }
        }
        nodes.reserve(count);
    }

    static void apply_node(Node &node, const L &op) {
        node.value = M::g(node.value, op);
        node.lazy = M::h(node.lazy, op);
    }

    void push(Node &node) {
        if (node.lazy == M::l()) return;
        apply_node(nodes[node.left], node.lazy);
        apply_node(nodes[node.left + 1], node.lazy);
        node.lazy = M::l();
    }

    void pull(Node &node) {
        node.value = M::f(nodes[node.left].value, nodes[node.left + 1].value);
    }

    void join(Node &node, long long l) {
        Node &left = nodes[node.left], &right = nodes[node.left + 1];
        if (right.mid && (node.mid ^ right.mid) > (l ^ node.mid)) {
            push(right);
            std::swap(node.mid, right.mid);
            std::swap(node.left, right.left);
            std::swap(right, nodes[node.left]);
            join(nodes[node.left], l);
        } else if (left.mid && (l ^ left.mid) > (left.mid ^ node.mid)) {
            push(left);
            std::swap(node.mid, left.mid);
            std::swap(node.left, left.left);
            std::swap(left, nodes[node.left + 1]);
            join(nodes[node.left + 1], node.mid);
        }
        pull(node);
    }

    template<bool point = false, class X>
    void update_node(Node &node, long long l, long long r, long long a, long long b, const X &op) {
        if (a <= l && r <= b) {
            if constexpr (point) node = {op, M::l()};
            else apply_node(node, op);
            return;
        }
        auto before = nodes.size();
        if (!node.mid) {
            node.mid = l < a ? a : b;
            node.left = before;
            nodes.push_back({M::initial(node.mid - l), M::l()});
            nodes.push_back({M::initial(r - node.mid), M::l()});
        }
        push(node);
        if (a < node.mid) update_node<point>(nodes[node.left], l, node.mid, a, b, op);
        if (node.mid < b) update_node<point>(nodes[node.left + 1], node.mid, r, a, b, op);
        if (nodes.size() == before) pull(node);
        else join(node, l);
    }

    template<bool Right, class F>
    long long search_node(const Node &node, long long l, long long r, long long start,
                          T &acc, F &cond, const L &carry) const {
        const long long end = Right ? n : 0;
        if (Right ? r <= start : start <= l) return end;
        auto append = [&](const T &v) { return Right ? M::f(acc, v) : M::f(v, acc); };
        if (Right ? start <= l : r <= start) {
            T next = append(carry == M::l() ? node.value : M::g(node.value, carry));
            if (cond(next)) {
                acc = std::move(next);
                return end;
            }
            if (r - l == 1) return Right ? l : r;
        }
        L down = M::h(node.lazy, carry);
        if (!node.mid) {
            long long first = Right ? std::max(l, start) : std::min(r, start);
            long long lo = 0, hi = Right ? r - first : first - l;
            auto value = [&](long long len) { return append(M::g(M::initial(len), down)); };
            if (l < start && start < r) {
                T next = value(hi);
                if (cond(next)) {
                    acc = std::move(next);
                    return end;
                }
            }
            while (hi - lo > 1) {
                long long mid = lo + (hi - lo) / 2;
                if (cond(value(mid))) lo = mid;
                else hi = mid;
            }
            return Right ? first + lo : first - lo;
        }
        const Node &left = nodes[node.left], &right = nodes[node.left + 1];
        if constexpr (Right) {
            long long bound = search_node<Right>(left, l, node.mid, start, acc, cond, down);
            if (bound != end) return bound;
            return search_node<Right>(right, node.mid, r, start, acc, cond, down);
        } else {
            long long bound = search_node<Right>(right, node.mid, r, start, acc, cond, down);
            if (bound != end) return bound;
            return search_node<Right>(left, l, node.mid, start, acc, cond, down);
        }
    }

    T query_node(const Node &node, long long l, long long r, long long a, long long b) const {
        if (a <= l && r <= b) return node.value;
        auto part = [&]() -> T {
            if (!node.mid) return M::initial(std::min(r, b) - std::max(l, a));
            if (b <= node.mid) return query_node(nodes[node.left], l, node.mid, a, b);
            if (node.mid <= a) return query_node(nodes[node.left + 1], node.mid, r, a, b);
            return M::f(query_node(nodes[node.left], l, node.mid, a, b),
                        query_node(nodes[node.left + 1], node.mid, r, a, b));
        };
        T value = part();
        return node.lazy == M::l() ? value : M::g(value, node.lazy);
    }
};

#endif

/**
 * @brief 動的遅延セグメント木
 */
