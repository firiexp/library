#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_SEGTREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_SEGMENTTREE_PERSISTENT_SEGTREE_CPP

template<class M>
struct PersistentSegmentTree {
    using T = typename M::T;
    using Id = unsigned;

    class Cursor {
        friend struct PersistentSegmentTree;
        const PersistentSegmentTree* owner_;
        Id id_;
        int l_, r_;
        unsigned char h_, part_;

        Cursor(const PersistentSegmentTree* owner, Id id, int l, int r, int h, int part = 0)
            : owner_(owner), id_(id), l_(l), r_(r), h_(h), part_(part) {}

    public:
#if defined(__GNUC__) || defined(__clang__)
        __attribute__((always_inline))
#endif
        T all_query() const {
            const auto& a = owner_->node;
            if (!h_) return owner_->scan(id_, r_ - l_);
            if (!part_) return a[id_].val;
            const auto* c = a[id_].child + 2 * (part_ - 1);
            if (h_ > 1) return M::f(a[c[0]].val, a[c[1]].val);
            int len = r_ - l_;
            return M::f(owner_->scan(c[0], len / 2), owner_->scan(c[1], len - len / 2));
        }
        pair<int, int> range() const { return {l_, r_}; }
        bool empty() const { return l_ == r_; }
        bool is_leaf() const { return r_ - l_ == 1; }
        int index() const {
            check(is_leaf());
            return l_;
        }
    };

    struct Children {
        Cursor low, high;
    };

    struct Node {
        T val;
        Id child[4];
    };

    int n, levels = 0, stride;
    vector<Node> node;
    vector<T> leaf;
    Id initial_root = 0;
    int count_versions = 1;

    explicit PersistentSegmentTree(int n) : n(n), leaf(4, M::e()) {
        check(0 <= n);
        node.push_back({M::e(), {}});
        if (n) levels = (bits(n) - 1) / 2;
        if (n && !levels) initial_root = 4 - n;
        stride = levels ? levels : n;
    }

    explicit PersistentSegmentTree(const vector<T>& v, size_t node_count = 0)
        : PersistentSegmentTree(int(v.size())) {
        check(v.size() <= size_t(numeric_limits<int>::max()));
        size_t groups = ((1U << (levels * 2)) - 1) / 3;
        initial_root = levels ? groups : n ? 4 : 0;
        reserve(node_count);
        node.reserve(groups + 1);
        leaf.insert(leaf.end(), v.begin(), v.end());
        if (levels) build(4, n, levels);
    }

    int size() const { return n; }
    int latest_version() const { return count_versions - 1; }
    int versions() const { return count_versions; }

    void reserve(size_t count) {
        if (!n) return;
        bool dense = levels ? initial_root != 0 : initial_root == 4;
        size_t initial = dense ? size_t(n) * 2 - 1 : 1;
        if (count <= initial) return;
        int h = bits(n - 1) + 1;
        size_t q = (count - initial - 1) / h + 1;
        node.reserve((levels ? size_t(initial_root) : 0) + 1 + q * levels);
        leaf.reserve(size_t(4) + (dense ? n : 0) + q * (((n - 1) >> (levels * 2)) + 1));
    }

    Cursor root_cursor(int t) const {
        return Cursor(this, version(t), 0, n, levels);
    }
    Cursor root_cursor() const { return root_cursor(latest_version()); }

    Children split(const Cursor& cur) const {
        check(cur.owner_ == this && !cur.empty() && !cur.is_leaf());
        int l = cur.l_, r = cur.r_, m = l + (r - l) / 2;
        int h = cur.h_;
        Id id = cur.id_;
        if (!h) return {Cursor(this, id, l, m, 0), Cursor(this, id + (m - l), m, r, 0)};
        if (!cur.part_) return {Cursor(this, id, l, m, h, 1), Cursor(this, id, m, r, h, 2)};
        const Id* c = node[id].child + 2 * (cur.part_ - 1);
        return {Cursor(this, c[0], l, m, h - 1), Cursor(this, c[1], m, r, h - 1)};
    }

    int set(int t, int k, const T& x) { return change<false>(t, k, x); }
    int set(int k, const T& x) { return set(latest_version(), k, x); }
    int add(int t, int k, const T& x) { return change<true>(t, k, x); }
    int add(int k, const T& x) { return add(latest_version(), k, x); }
    T all_query(int t) const { return value(version(t), n, levels); }
    T all_query() const { return all_query(latest_version()); }
    T get(int k) const { return get(latest_version(), k); }
    T operator[](const int& k) const { return get(k); }

    T get(int t, int k) const {
        check(!n || (0 <= k && k < n));
        Id id = version(t);
        int len = n;
        for (int h = levels; h && id; --h) {
            int d = slot(len, k);
            id = node[id].child[d];
            k -= start(len, d);
            len = length(len, d);
        }
        return !id ? M::e() : leaf[id + k];
    }

    template<class F>
    int search_right(int t, int l, F cond) const {
        check(0 <= l && l <= n);
        T acc = M::e();
        int i = search<false>(version(t), 0, n, levels, l, cond, acc);
        return i < 0 ? n : i;
    }
    template<class F>
    int search_right(int l, F cond) const { return search_right(latest_version(), l, std::move(cond)); }

    template<class F>
    int search_left(int t, int r, F cond) const {
        check(0 <= r && r <= n);
        T acc = M::e();
        return search<true>(version(t), 0, n, levels, r, cond, acc) + 1;
    }
    template<class F>
    int search_left(int r, F cond) const { return search_left(latest_version(), r, std::move(cond)); }

    T query(int a, int b) const { return query(latest_version(), a, b); }

    T query(int t, int a, int b) const {
        a = max(a, 0);
        b = min(b, n);
        if (a >= b) return M::e();
        Id id = version(t);
        int len = n, h = levels;
        while (id && h) {
            if (!a && b == len) return node[id].val;
            int l = slot(len, a), r = slot(len, b - 1);
            const auto& p = node[id];
            --h;
            a -= start(len, l);
            b -= start(len, r);
            if (l == r) {
                id = p.child[l];
                len = length(len, l);
                continue;
            }
            Id i = p.child[l], j = p.child[r];
            int u = length(len, l), v = length(len, r);
            T x = M::e(), y = M::e();
            for (int k = l + 1; k < r; ++k) x = M::f(x, value(p.child[k], length(len, k), h));
            while (h && i && j && a && b != v) {
                --h;
                step<true>(i, u, a, h, x);
                step<false>(j, v, b, h, y);
            }
            int rest = h;
            while (rest && i && a) step<true>(i, u, a, --rest, x);
            while (h && j && b != v) step<false>(j, v, b, --h, y);
            x = M::f(rest ? node[i].val : scan(i + a, u - a), x);
            y = M::f(y, h ? node[j].val : scan(j, b));
            return M::f(x, y);
        }
        return !id ? M::e() : scan(id + a, b - a);
    }

private:
    static void check([[maybe_unused]] bool valid) {
#if defined(assert)
        assert(valid);
#elif defined(LOCAL)
        if (!valid) std::abort();
#endif
    }

    static int bits(unsigned n) {
#if defined(__GNUC__) || defined(__clang__)
        return n ? numeric_limits<unsigned>::digits - __builtin_clz(n) : 0;
#else
        int h = 0;
        for (; n; n >>= 1) ++h;
        return h;
#endif
    }

    Id version(int t) const {
        check(0 <= t && t < versions());
        return initial_root + Id(t) * stride;
    }

    template<bool left, class F>
    int search(Id id, int l, int len, int h, int end, F& cond, T& acc) const {
        if (!id || (left ? end <= l : l + len <= end)) return -1;
        auto take = [&](const T& x) {
            T next = left ? M::f(x, acc) : M::f(acc, x);
            if (!cond(next)) return false;
            acc = std::move(next);
            return true;
        };
        if (!h) {
            int first = left ? min(len, end - l) - 1 : max(0, end - l);
            for (int i = first; 0 <= i && i < len; i += left ? -1 : 1) {
                if (!take(leaf[id + i])) return l + i;
            }
            return -1;
        }
        if ((left ? l + len <= end : end <= l) && take(node[id].val)) return -1;
        for (int k = 0; k < 4; ++k) {
            int d = left ? 3 - k : k;
            int i = search<left>(node[id].child[d], l + start(len, d), length(len, d), h - 1,
                                 end, cond, acc);
            if (i >= 0) return i;
        }
        return -1;
    }

    static int start(int len, int d) { return int(1LL * len * d >> 2); }

    static int slot(int len, int k) {
        return (k >= start(len, 1)) + (k >= start(len, 2)) + (k >= start(len, 3));
    }

    static int length(int len, int d) { return start(len, d + 1) - start(len, d); }

    T scan(Id k, int len) const {
        if (len < 2) return len ? T(leaf[k]) : M::e();
        T x = M::f(leaf[k], leaf[k + 1]);
        if (len == 2) return x;
        if (len == 3) return M::f(x, leaf[k + 2]);
        return M::f(x, M::f(leaf[k + 2], leaf[k + 3]));
    }

    T value(Id id, int len, int h) const {
        return h ? node[id].val : scan(id, len);
    }

    T pull(const Id* c, int len, int h) const {
        if (h) {
            T a = M::f(node[c[0]].val, node[c[1]].val);
            T b = M::f(node[c[2]].val, node[c[3]].val);
            return M::f(a, b);
        }
        T a = M::f(scan(c[0], length(len, 0)), scan(c[1], length(len, 1)));
        T b = M::f(scan(c[2], length(len, 2)), scan(c[3], length(len, 3)));
        return M::f(a, b);
    }

    Id append(const Id* c, int len, int h) {
        node.push_back({pull(c, len, h), {c[0], c[1], c[2], c[3]}});
        return node.size() - 1;
    }

    Id build(Id l, int len, int h) {
        if (!h) return l;
        Id c[4];
        for (int d = 0; d < 4; ++d) c[d] = build(l + start(len, d), length(len, d), h - 1);
        return append(c, len, h - 1);
    }

    template<bool Add>
    int change(int t, int k, const T& x) {
        Id id = version(t);
        int len = n;
        check(versions() < numeric_limits<int>::max());
        check(!n || (0 <= k && k < n));
        check(node.size() <= numeric_limits<Id>::max() - levels);
        check(leaf.size() <= numeric_limits<Id>::max() - 4);
        if (!n) return count_versions++;
        struct Step {
            Id child[4];
            int d, len;
        };
        const int height = levels;
        Step path[numeric_limits<int>::digits / 2 + 1];
        for (int h = height; h; --h) {
            int d = slot(len, k);
            auto& p = path[h - 1];
            copy_n(node[id].child, 4, p.child);
            p.d = d;
            p.len = len;
            id = p.child[d];
            k -= start(len, d);
            len = length(len, d);
        }
        Id dest = leaf.size();
        T v = Add ? M::f(leaf[id + k], x) : x;
        for (int j = 0; j < len; ++j) leaf.push_back(j == k ? v : leaf[id + j]);
        for (int h = 0; h < height; ++h) {
            auto& p = path[h];
            p.child[p.d] = dest;
            dest = append(p.child, p.len, h);
        }
        ++count_versions;
        check(dest == version(latest_version()));
        return latest_version();
    }

    template<bool suffix>
    void step(Id& id, int& len, int& k, int h, T& res) const {
        int d = slot(len, suffix ? k : k - 1);
        auto part = [&](int i) { return value(node[id].child[i], length(len, i), h); };
        if constexpr (suffix) {
            if (d < 3) res = M::f(part(3), res);
            if (d < 2) res = M::f(part(2), res);
            if (d < 1) res = M::f(part(1), res);
        } else {
            if (d > 0) res = M::f(res, part(0));
            if (d > 1) res = M::f(res, part(1));
            if (d > 2) res = M::f(res, part(2));
        }
        id = node[id].child[d];
        k -= start(len, d);
        len = length(len, d);
    }
};

#endif

/**
 * @brief 永続セグメント木
 */
