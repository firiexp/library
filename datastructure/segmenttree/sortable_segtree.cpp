#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SORTABLE_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_SORTABLE_SEGTREE_CPP

#include "segtree.cpp"
#include "../ordered_set/fast_set.cpp"

template<class M>
class SortableSegmentTree {
public:
    using T = typename M::T;
    struct NodeStats {
        size_t allocations, releases, live, peak_live, slots;
    };

private:
    struct Node {
        int left, right, count;
        unsigned key, mask;
        T forward, backward;
    };
    int n, free_head = 0;
    uint64_t upper;
    vector<Node> nodes;
    vector<int> roots;
    vector<uint8_t> descending;
    FastSet starts;
    SegmentTree<M> outer;
    size_t allocations = 0, free_count = 0;

    static int checked_size(size_t size) {
        assert(size <= size_t(numeric_limits<int>::max() / 4) + 1);
        return int(size);
    }

    int allocate(Node node) {
        int id;
        if (free_head) {
            id = free_head;
            free_head = nodes[id].left;
            --free_count;
            nodes[id] = std::move(node);
        } else {
            id = nodes.size();
            nodes.push_back(std::move(node));
        }
        ++allocations;
        return id;
    }

    void release(int id) {
        nodes[id] = {free_head, 0, 0, 0, 0, M::e(), M::e()};
        free_head = id;
        ++free_count;
    }

    void pull(int id) {
        int l = nodes[id].left, r = nodes[id].right;
        nodes[id].count = nodes[l].count + nodes[r].count;
        nodes[id].key = nodes[l].key;
        nodes[id].forward = M::f(nodes[l].forward, nodes[r].forward);
        nodes[id].backward = M::f(nodes[r].backward, nodes[l].backward);
    }

    int singleton(unsigned key, const T &value) {
        return allocate({0, 0, 1, key, 0, value, value});
    }

    pair<int, int> split(int id, int count) {
        assert(0 < count && count < nodes[id].count);
        int l = nodes[id].left, r = nodes[id].right;
        int left_count = nodes[l].count;
        if (count < left_count) {
            auto parts = split(l, count);
            nodes[id].left = parts.second;
            pull(id);
            return {parts.first, id};
        }
        if (count == left_count) {
            release(id);
            return {l, r};
        }
        auto parts = split(r, count - left_count);
        nodes[id].right = parts.first;
        pull(id);
        return {id, parts.second};
    }

    static unsigned top_bit(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return 1u << (numeric_limits<unsigned>::digits - 1 - __builtin_clz(x));
#else
        unsigned bit = 1;
        while (x /= 2) bit *= 2;
        return bit;
#endif
    }

    int meld(int a, int b) {
        unsigned mask_a = nodes[a].mask, mask_b = nodes[b].mask;
        unsigned key_a = nodes[a].key, key_b = nodes[b].key;
        unsigned diff = key_a ^ key_b;
        unsigned mask = max(mask_a, mask_b);
        if (diff && (diff >> 1) >= mask) {
            if (key_a > key_b) swap(a, b);
            unsigned branch = top_bit(diff);
            int id = allocate({a, b, 0, 0, branch, M::e(), M::e()});
            pull(id);
            return id;
        }
        if (mask_a == mask_b) {
            assert(mask_a != 0);
            int left = nodes[b].left, right = nodes[b].right;
            release(b);
            if (mask_a == 0) return a;
            nodes[a].left = meld(nodes[a].left, left);
            nodes[a].right = meld(nodes[a].right, right);
        } else {
            if (mask_a < mask_b) swap(a, b);
            if (nodes[b].key & mask) nodes[a].right = meld(nodes[a].right, b);
            else nodes[a].left = meld(nodes[a].left, b);
        }
        pull(a);
        return a;
    }

    T product(int start) const {
        const auto &node = nodes[roots[start]];
        return descending[start] ? node.backward : node.forward;
    }

    T fold_node(int id, int l, int r, bool reverse) const {
        const auto &node = nodes[id];
        if (l == 0 && r == node.count) return reverse ? node.backward : node.forward;
        int first = node.left, second = node.right;
        if (reverse) swap(first, second);
        int count = nodes[first].count;
        if (r <= count) return fold_node(first, l, r, reverse);
        if (l >= count) return fold_node(second, l - count, r - count, reverse);
        return M::f(fold_node(first, l, count, reverse),
                    fold_node(second, 0, r - count, reverse));
    }

    void cut(int start, int position) {
        int offset = position - start;
        int count = descending[start] ? nodes[roots[start]].count - offset : offset;
        auto parts = split(roots[start], count);
        if (descending[start]) swap(parts.first, parts.second);
        roots[start] = parts.first;
        roots[position] = parts.second;
        descending[position] = descending[start];
        starts.insert(position);
    }

    int isolate(int start, int l, int r) {
        if (start < l) cut(start, l);
        if (r == n || roots[r]) return r;
        cut(l + nodes[roots[l]].count > r ? l : starts.prev(r), r);
        return r + nodes[roots[r]].count;
    }

    void refresh(int first, int end) {
        auto &seg = outer.seg;
        unsigned base = outer.sz;
        for (int p = first; p < end; ) {
            unsigned x = base + p;
            seg[x] = product(p);
            p += nodes[roots[p]].count;
            unsigned y = base + p;
            unsigned mask = (y == base * 2 ? base : top_bit(x ^ y)) - 1;
#if defined(__GNUC__) || defined(__clang__)
            for (unsigned bits = y & mask; bits; bits &= bits - 1)
                seg[(y >> __builtin_ctz(bits)) - 1] = M::e();
            for (unsigned bits = ~x & mask; bits; bits &= bits - 1)
                seg[(x >> __builtin_ctz(bits)) + 1] = M::e();
#else
            for (unsigned a = x, b = y, m = mask; m; a /= 2, b /= 2, m /= 2) {
                if (b & 1) seg[b - 1] = M::e();
                if (!(a & 1)) seg[a + 1] = M::e();
            }
#endif
            for (; mask; mask /= 2, x /= 2)
                seg[x / 2] = M::f(seg[x & ~1u], seg[x | 1]);
        }
        if (end == outer.sz) return;
        for (unsigned i = (base + end) / 2; i; i /= 2)
            seg[i] = M::f(seg[2 * i], seg[2 * i + 1]);
    }

    void sort_range(int l, int r, bool reverse) {
        assert(0 <= l && l <= r && r <= n);
        if (r - l <= 1) return;
        int start = roots[l] ? l : starts.prev(l);
        int finish = start + nodes[roots[start]].count;
        if (finish >= r) {
            if (descending[start] == reverse) return;
            if (l == start && r == finish) {
                descending[l] = reverse;
                outer.set(l, product(l));
                return;
            }
        }
        int end = isolate(start, l, r);
        int root = roots[l];
        for (int i = l + nodes[root].count; i < r; ) {
            int next = i + nodes[roots[i]].count;
            root = meld(root, roots[i]);
            roots[i] = 0;
            starts.erase(i);
            i = next;
        }
        roots[l] = root;
        descending[l] = reverse;
        refresh(start, end);
    }

public:
    SortableSegmentTree(const vector<int> &keys, const vector<T> &values,
                        uint64_t key_upper = uint64_t(1) << 31)
        : n(checked_size(keys.size())), upper(key_upper), roots(n), descending(n),
          starts(n, [](unsigned) { return true; }), outer(n) {
        assert(upper > 0 && keys.size() == values.size());
        nodes.reserve(n ? size_t(n) * 2 : 1);
        nodes.push_back({0, 0, 0, 0, 0, M::e(), M::e()});
        for (int i = 0; i < n; ++i) {
            assert(keys[i] >= 0 && uint64_t(keys[i]) < key_upper);
            roots[i] = singleton(keys[i], values[i]);
            outer.set_raw(i, values[i]);
        }
        outer.build();
    }

    int size() const { return n; }

    pair<int, T> get(int position) const {
        assert(0 <= position && position < n);
        int start = roots[position] ? position : starts.prev(position);
        int id = roots[start], rank = position - start;
        if (descending[start]) rank = nodes[id].count - 1 - rank;
        while (nodes[id].mask) {
            int child = nodes[id].left;
            if (rank < nodes[child].count) {
                id = child;
            } else {
                rank -= nodes[child].count;
                id = nodes[id].right;
            }
        }
        return {int(nodes[id].key), nodes[id].forward};
    }

    void set(int position, int key, const T &value) {
        assert(0 <= position && position < n);
        assert(key >= 0 && uint64_t(key) < upper);
        Node leaf{0, 0, 1, unsigned(key), 0, value, value};
        if (nodes[roots[position]].count == 1) {
            nodes[roots[position]] = std::move(leaf);
            outer.set(position, value);
            return;
        }
        int first = roots[position] ? position : starts.prev(position);
        int end = isolate(first, position, position + 1);
        nodes[roots[position]] = std::move(leaf);
        descending[position] = false;
        refresh(first, end);
    }

    void sort_ascending(int l, int r) { sort_range(l, r, false); }
    void sort_descending(int l, int r) { sort_range(l, r, true); }

    T all_query() const { return outer.all_query(); }

    T query(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        int start = roots[l] ? l : starts.prev(l), end = start + nodes[roots[start]].count;
        if (r <= end) return fold_node(roots[start], l - start, r - start, descending[start]);
        if (l == start && (r == n || roots[r])) return outer.query(l, r);
        int last = starts.prev(r - 1);
        T result = l == start ? outer.query(l, last)
            : M::f(fold_node(roots[start], l - start, end - start, descending[start]),
                   outer.query(end, last));
        return M::f(result, fold_node(roots[last], 0, r - last, descending[last]));
    }

    NodeStats node_stats() const {
        size_t slots = nodes.size() - 1;
        size_t live = slots - free_count;
        return {allocations, allocations - live, live, slots, slots};
    }
};

#endif

/**
 * @brief 区間ソートと区間積が可能なセグメント木
 */
