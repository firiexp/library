#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_DYNAMIC_SEGTREE_CPP

template<class M>
struct DynamicSegmentTree {
    using T = typename M::T;
    static constexpr int Block = 16;

    struct Node {
        T val;
        long long key;
        int child[2] = {-1, -1};

        bool single() const { return child[0] == -1; }
        bool branch() const { return child[1] != -1; }
        bool contains(long long k) const {
            long long diff = key ^ k;
            return branch() ? (diff >> 1) < (key & -key) : diff < Block;
        }
        size_t offset() const { return size_t(child[0]) * Block; }
    };

    long long n;
    vector<Node> node;
    vector<T> data;
    int root = -1;

    explicit DynamicSegmentTree(long long n): n(n) {
        assert(n >= 0);
    }

    long long size() const { return n; }
    void reserve(size_t sz) { node.reserve(sz); }

    void set(long long k, const T &x) {
        assert(0 <= k && k < n);
        update<false>(k, x);
    }

    void add(long long k, const T &x) {
        assert(0 <= k && k < n);
        update<true>(k, x);
    }

    T query(long long a, long long b) const {
        assert(0 <= a && a <= b && b <= n);
        if (root == -1 || b <= a) return M::e();
        if (a == 0 && b == n) return node[root].val;
        return query_(root, a, b);
    }

    T all_query() const { return root == -1 ? M::e() : node[root].val; }

    T get(long long k) const {
        assert(0 <= k && k < n);
        if (root == -1) return M::e();
        int id = root;
        while (node[id].branch()) {
            const Node &v = node[id];
            id = v.child[k >= v.key];
        }
        const Node &v = node[id];
        if (v.single()) return k == v.key ? v.val : M::e();
        return v.contains(k) ? data[v.offset() + (k - v.key)] : M::e();
    }

    T operator[](long long k) const { return get(k); }

    template<class F>
    long long search_right(long long l, F cond) const {
        assert(0 <= l && l <= n);
        assert(cond(M::e()));
        T acc = M::e();
        return root == -1 ? n : search_<true>(root, l, acc, cond);
    }

    template<class F>
    long long search_left(long long r, F cond) const {
        assert(0 <= r && r <= n);
        assert(cond(M::e()));
        T acc = M::e();
        return root == -1 ? 0 : search_<false>(root, r, acc, cond);
    }

private:
    static int bound(long long x) {
        return x <= 0 ? 0 : x < Block ? int(x) : Block;
    }

    template<bool Add>
    void update(long long k, const T &x) {
        if (!n) return;
        if (root == -1) {
            node.push_back({x, k});
            root = 0;
        } else if (node[root].single() && node[root].key == k) {
            if constexpr (Add) node[root].val = M::f(node[root].val, x);
            else node[root].val = x;
        } else {
            descend<Add>(k, x);
        }
    }

    template<bool Add>
    void update_leaf(Node &v, long long k, const T &x) {
        if (v.single()) {
            if (k == v.key) {
                if constexpr (Add) v.val = M::f(v.val, x);
                else v.val = x;
                return;
            }
            size_t offset = data.size();
            data.resize(offset + Block, M::e());
            data[offset + (v.key & (Block - 1))] = v.val;
            v.key &= -Block;
            v.child[0] = offset / Block;
        }
        size_t offset = v.offset(), pos = offset + (k - v.key);
        if constexpr (Add) data[pos] = M::f(data[pos], x);
        else data[pos] = x;
        T val = data[offset];
        int len = bound(n - v.key);
        for (int i = 1; i < len; ++i) val = M::f(val, data[offset + i]);
        v.val = std::move(val);
    }

    template<bool Add>
    void descend(long long k, const T &x) {
        int path[63], depth = 0;
        int *link = &root;
        while (node[*link].branch() && node[*link].contains(k)) {
            path[depth++] = *link;
            auto &v = node[*link];
            link = &v.child[k >= v.key];
        }
        Node &v = node[*link];
        if (v.contains(k)) {
            update_leaf<Add>(v, k, x);
        } else {
#if defined(__GNUC__) || defined(__clang__)
            long long bit = 1LL << (__builtin_clzll(1) - __builtin_clzll(k ^ v.key));
#else
            long long bit = 1;
            for (long long d = k ^ v.key; d > 1; d >>= 1) bit <<= 1;
#endif
            long long mid = (k | v.key) & -bit;
            int l = *link, r = node.size();
            if (k < mid) swap(l, r);
            *link = node.size() + 1;
            node.push_back({x, k});
            node.push_back({M::f(node[l].val, node[r].val), mid, {l, r}});
        }
        while (depth) {
            Node &v = node[path[--depth]];
            v.val = M::f(node[v.child[0]].val, node[v.child[1]].val);
        }
    }

    T query_(int id, long long a, long long b) const {
        const Node &v = node[id];
        if (v.branch()) {
            if (b <= v.key) return query_(v.child[0], a, b);
            if (v.key <= a) return query_(v.child[1], a, b);
            T left = a == 0 ? node[v.child[0]].val : query_(v.child[0], a, n);
            T right = b == n ? node[v.child[1]].val : query_(v.child[1], 0, b);
            return M::f(left, right);
        }
        if (v.single()) return a <= v.key && v.key < b ? v.val : M::e();
        size_t offset = v.offset();
        T res = M::e();
        int hi = bound(b - v.key);
        for (int i = bound(a - v.key); i < hi; ++i) res = M::f(res, data[offset + i]);
        return res;
    }

    template<bool Right, class F>
    long long search_(int id, long long a, T &acc, F &cond) const {
        long long end = Right ? n : 0;
        const Node &v = node[id];
        if (v.single() || a == (Right ? 0 : n)) {
            if (v.single() && (Right ? v.key < a : a <= v.key)) return end;
            T next = Right ? M::f(acc, v.val) : M::f(v.val, acc);
            if (cond(next)) {
                acc = std::move(next);
                return end;
            }
            if (v.single()) return v.key + (Right ? 0 : 1);
        }
        if (!v.branch()) {
            size_t offset = v.offset();
            int start = bound(a - v.key);
            for (int j = Right ? start : start - 1; Right ? j < Block : j >= 0; j += Right ? 1 : -1) {
                acc = Right ? M::f(acc, data[offset + j]) : M::f(data[offset + j], acc);
                if (!cond(acc)) return v.key + j + (Right ? 0 : 1);
            }
            return end;
        }
        int first = v.child[!Right], second = v.child[Right];
        if (Right ? a >= v.key : a <= v.key) return search_<Right>(second, a, acc, cond);
        long long pos = search_<Right>(first, a, acc, cond);
        if (pos != end) return pos;
        return search_<Right>(second, Right ? 0 : n, acc, cond);
    }
};

#endif

/**
 * @brief 動的セグメント木
 */
