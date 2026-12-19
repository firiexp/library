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
        uint32_t key, mask;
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

    int allocate(Node node) {
        int id;
        if (free_head) {
            id = free_head;
            free_head = nodes[id].left;
            --free_count;
            nodes[id] = move(node);
        } else {
            id = nodes.size();
            nodes.push_back(move(node));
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

    int singleton(uint32_t key, const T &value) {
        return allocate({0, 0, 1, key, 0, value, value});
    }

    pair<int, int> split(int id, int count) {
        if (count == 0) return {0, id};
        if (count == nodes[id].count) return {id, 0};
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

    int meld(int a, int b) {
        uint32_t mask_a = nodes[a].mask, mask_b = nodes[b].mask;
        uint32_t key_a = nodes[a].key, key_b = nodes[b].key;
        uint32_t diff = key_a ^ key_b;
        uint32_t mask = max(mask_a, mask_b);
        if (diff && (diff >> 1) >= mask) {
            if (key_a > key_b) swap(a, b);
            uint32_t branch = uint32_t(1) << (31 - __builtin_clz(diff));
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

    void cut(int position) {
        if (starts.contains(position)) return;
        int start = starts.prev(position);
        int offset = position - start;
        int count = descending[start] ? nodes[roots[start]].count - offset : offset;
        auto parts = split(roots[start], count);
        if (descending[start]) swap(parts.first, parts.second);
        roots[start] = parts.first;
        roots[position] = parts.second;
        descending[position] = descending[start];
        outer.set(start, product(start));
        outer.set(position, product(position));
        starts.insert(position);
    }

    void sort_range(int l, int r, bool reverse) {
        if (l == r) return;
        cut(r);
        cut(l);
        int root = roots[l];
        for (int start = starts.next(l + 1); start < r; start = starts.next(start + 1)) {
            root = meld(root, roots[start]);
            roots[start] = 0;
            outer.set(start, M::e());
            starts.erase(start);
        }
        roots[l] = root;
        descending[l] = reverse;
        outer.set(l, product(l));
    }

public:
    SortableSegmentTree(const vector<int> &keys, const vector<T> &values,
                        uint64_t key_upper = uint64_t(1) << 31)
        : n(keys.size()), upper(key_upper), roots(n), descending(n),
          starts(vector<bool>(n + 1, true)), outer(n) {
        assert(upper > 0);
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
        int start = starts.prev(position);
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
        assert(key >= 0 && uint64_t(key) < upper);
        cut(position);
        cut(position + 1);
        release(roots[position]);
        roots[position] = singleton(key, value);
        descending[position] = false;
        outer.set(position, value);
    }

    void sort_ascending(int l, int r) { sort_range(l, r, false); }
    void sort_descending(int l, int r) { sort_range(l, r, true); }

    T all_query() const { return outer.all_query(); }

    T query(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return M::e();
        int start = starts.prev(l), end = starts.next(start + 1);
        if (r <= end) return fold_node(roots[start], l - start, r - start, descending[start]);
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
