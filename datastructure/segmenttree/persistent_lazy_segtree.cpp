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

    struct Action {
        L op = M::l();
        bool active = false;
    };

    struct Span {
        int base, cut;
        L before, after;
        Span(int id, int k, const Action &a, const Action &b)
            : base(a.active ? id : ~id), cut(b.active ? k : -k), before(a.op), after(b.op) {}
        int id() const { return base < 0 ? ~base : base; }
        int pos() const { return abs(cut); }
        Action left() const { return {before, base >= 0}; }
        Action right() const { return {after, cut > 0}; }
    };

    template<class V>
    struct Pages {
        vector<vector<V>> data;
        int count = 0;

        const V &operator[](int i) const { return data[i / block][i % block]; }
        V &operator[](int i) { return data[i / block][i % block]; }

        int add(V &&v) {
            assert(count < max_count);
            if (count % block == 0) {
                data.emplace_back();
                if (count) data.back().reserve(block);
            }
            data.back().push_back(std::move(v));
            return count++;
        }
    };

    int n, initial;
    Pages<Span> spans;
    vector<Node> node;
    vector<int> root;
    Pages<Pending> pending;

    explicit PersistentLazySegmentTree(int n) : n(n) {
        assert(0 <= n);
        if (n) node.push_back({M::e(), 0, 0});
        root.push_back(n ? 0 : -1);
        initial = node.size();
    }

    explicit PersistentLazySegmentTree(const vector<T> &values, size_t node_count = 0) : n(values.size()) {
        assert(values.size() <= size_t(max_count) / 2 + 1);
        reserve(max(node_count, n ? 2 * (size_t)n - 1 : 0));
        root.push_back(n ? build(0, n, values) : -1);
        initial = node.size();
    }

    void reserve(size_t node_count) { node.reserve(node_count); }

    int versions() const { return root.size(); }
    int latest_version() const { return versions() - 1; }

    int size() const { return n; }

    int set(int t, int k, const T &x) {
        assert(0 <= t && t < versions() && 0 <= k && k < n);
        return append(update_node<true>(root[t], k, k + 1, 0, n, x, {}));
    }

    int set(int k, const T &x) { return set(latest_version(), k, x); }

    int apply(int t, int l, int r, const L &op) {
        assert(0 <= t && t < versions() && 0 <= l && l <= r && r <= n);
        int id = root[t];
        if (l < r) {
            id = n < min_span ? update_node<false, false>(id, l, r, 0, n, op, {}) :
                                update_node<false, true>(id, l, r, 0, n, op, {});
        }
        return append(id);
    }

    int apply(int l, int r, const L &op) { return apply(latest_version(), l, r, op); }

    int copy_range(int dst, int src, int l, int r) {
        assert(0 <= dst && dst < versions() && 0 <= src && src < versions());
        assert(0 <= l && l <= r && r <= n);
        int id = root[dst];
        if (l < r && root[dst] != root[src]) {
            id = n < min_span ? copy_node<false>(id, root[src], l, r, 0, n, {}, {}) :
                                copy_node<true>(id, root[src], l, r, 0, n, {}, {});
        }
        return append(id);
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
        int id = root[t], len = n;
        Action carry;
        while (true) {
            id = descend(id, carry);
            if (len == 1) break;
            if (id < initial) {
                if (initial > 1) {
                    while (len > 1) {
                        int m = len / 2;
                        if (k < m) id -= 2 * (len - m), len = m;
                        else --id, len -= m, k -= m;
                    }
                }
                break;
            }
            if (compressed(id)) {
                const auto &s = spans[node[id].left];
                inherit(carry, k < s.pos() ? s.left() : s.right());
                id = s.id();
                continue;
            }
            int m = len / 2;
            if (k < m) id = node[id].left, len = m;
            else id = node[id].right, len -= m, k -= m;
        }
        return carry.active ? M::g(node[id].val, carry.op) : node[id].val;
    }
    T get(int k) const { return get(latest_version(), k); }

    template<class F>
    int search_right(int t, int l, F cond) const {
        assert(0 <= t && t < versions() && 0 <= l && l <= n);
        if (l == n) return n;
        T acc = M::e();
        return search_node<true>(root[t], l, n, 0, n, acc, cond, {});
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
        return search_node<false>(root[t], 0, r, 0, n, acc, cond, {});
    }

    template<class F>
    int search_left(int r, F cond) const {
        return search_left(latest_version(), r, std::move(cond));
    }

private:
    static constexpr int block = 2048;
    static constexpr int min_span = 128;
    static constexpr int max_count = numeric_limits<int>::max();
    static constexpr int marker = numeric_limits<int>::min();

    int append(int id) {
        assert(root.size() < max_count && node.size() <= max_count);
        root.push_back(id);
        return latest_version();
    }

    template<bool Right, bool Base = false, class F>
    int search_node(int ref, int a, int b, int l, int r, T &acc, F &cond, Action carry) const {
        int id = descend(ref, carry), limit = Right ? n : 0;
        auto extend = [&](int v, const Action &op) {
            auto add = [&](const T &x) { return Right ? M::f(acc, x) : M::f(x, acc); };
            const auto &x = node[v].val;
            T next = op.active ? add(M::g(x, op.op)) : add(x);
            if (!cond(next)) return false;
            acc = std::move(next);
            return true;
        };
        bool fail = false;
        while (true) {
            if (!fail && a <= l && r <= b) {
                if (extend(id, carry)) return limit;
                fail = true;
            }
            if (r - l == 1) return Right ? l : r;
            if (!Base && compressed(id)) {
                const auto &s = spans[node[id].left];
                int k = l + s.pos();
                auto step = [&](bool before) {
                    Action next = carry;
                    inherit(next, before ? s.left() : s.right());
                    return search_node<Right, true>(s.id(), before ? a : max(a, k), before ? min(b, k) : b,
                                                    l, r, acc, cond, next);
                };
                if (Right ? a < k : k < b) {
                    int z = step(Right);
                    if (z != limit) return z;
                }
                return (Right ? k < b : a < k) ? step(!Right) : limit;
            }
            int m = l + (r - l) / 2;
            auto split = [&]() -> pair<int, int> {
                if constexpr (Base) return initial == 1 ? pair{0, 0} : pair{id - 2 * (r - m), id - 1};
                else return {node[id].left, node[id].right};
            };
            auto [x, y] = split();
            int first = Right ? x : y, second = Right ? y : x;
            if (!fail) {
                if (Right ? a < m : m < b) {
                    if (Right ? b <= m : a >= m) {
                        id = descend(first, carry);
                        if constexpr (Right) r = m;
                        else l = m;
                        continue;
                    }
                    int z = search_node<Right, Base>(first, a, b, Right ? l : m, Right ? m : r, acc, cond, carry);
                    if (z != limit) return z;
                }
            } else {
                Action next = carry;
                int v = descend(first, next);
                if (!extend(v, next)) {
                    id = v;
                    carry = std::move(next);
                    if constexpr (Right) r = m;
                    else l = m;
                    continue;
                }
            }
            id = descend(second, carry);
            if constexpr (Right) l = m;
            else r = m;
        }
    }

    int make_parent(int left, int right) {
        node.push_back({M::f(value(left), value(right)), left, right});
        return node.size() - 1;
    }

    int build(int l, int r, const vector<T> &values) {
        if (r - l == 1) {
            node.push_back({values[l], 0, 0});
            return node.size() - 1;
        }
        int mid = l + (r - l) / 2;
        int left = build(l, mid, values), right = build(mid, r, values);
        node.push_back({M::f(node[left].val, node[right].val), left, right});
        return node.size() - 1;
    }

    const Pending &deferred(int id) const { return pending[-id - 1]; }

    T value(int id) const {
        if (id >= 0) return node[id].val;
        const auto &x = deferred(id);
        return M::g(node[x.base].val, x.op);
    }

    int store(int id, const L &op) { return -1 - pending.add({id, op}); }

    int apply_copy(int id, const L &op) {
        if (id >= 0) return store(id, op);
        const auto &x = deferred(id);
        return store(x.base, M::h(x.op, op));
    }

    int descend(int id, Action &carry) const {
        if (id >= 0) return id;
        const auto &x = deferred(id);
        carry.op = carry.active ? M::h(x.op, carry.op) : x.op;
        carry.active = true;
        return x.base;
    }

    int attach(int id, const Action &carry) {
        return carry.active ? apply_copy(id, carry.op) : id;
    }

    bool compressed(int id) const { return node[id].right == marker; }

    static void inherit(Action &carry, const Action &x) {
        if (x.active) {
            carry.op = carry.active ? M::h(x.op, carry.op) : x.op;
            carry.active = true;
        }
    }

    int split(int id, int a, int b, int l, int r, const Action &outside, const Action &inside) {
        return a <= l ? span_node(id, b - l, r - l, inside, outside) :
                        span_node(id, a - l, r - l, outside, inside);
    }

    int span_node(int id, int cut, int len, const Action &a, const Action &b, int i = -1) {
        assert(0 < cut && cut < len && 0 <= id && id < initial);
        T left = M::e(), right = M::e();
        if (initial > 1) {
            int k = cut, v = id;
            while (len > 1) {
                int m = len / 2, l = v - 2 * (len - m), r = v - 1;
                if (k >= m) left = M::f(left, node[l].val);
                if (k <= m) right = M::f(node[r].val, right);
                if (k == m) break;
                if (k < m) v = l, len = m;
                else v = r, k -= m, len -= m;
            }
        }
        if (a.active) left = M::g(left, a.op);
        if (b.active) right = M::g(right, b.op);
        if (i < 0) {
            i = spans.add({id, cut, a, b});
        } else {
            spans[i].base = a.active ? id : ~id;
            spans[i].cut = b.active ? cut : -cut;
        }
        node.push_back({M::f(left, right), i, marker});
        return node.size() - 1;
    }

    void open(int id, int len) {
        int i = node[id].left;
        const auto &s = spans[i];
        int m = len / 2, k = s.pos();
        int x = node[s.id()].left, y = node[s.id()].right;
        int l = k < m ? span_node(x, k, m, s.left(), s.right(), i) : attach(x, s.left());
        int r = k > m ? span_node(y, k - m, len - m, s.left(), s.right(), i) : attach(y, s.right());
        node[id].left = l;
        node[id].right = r;
    }

    static bool simple(int a, int b, int l, int r) {
        return min_span <= r - l && r - l <= 65536 && (a <= l || r <= b);
    }

    template<bool point, bool use_span = true, class X>
    int update_node(int id, int a, int b, int l, int r, const X &op, Action carry) {
        if (a <= l && r <= b) {
            if constexpr (point) {
                node.push_back({op, 0, 0});
                return node.size() - 1;
            } else return apply_copy(id, carry.active ? M::h(carry.op, op) : op);
        }
        id = descend(id, carry);
        if constexpr (use_span && !point) {
            if (id < initial && simple(a, b, l, r)) {
                return split(id, a, b, l, r, carry, {carry.active ? M::h(carry.op, op) : op, true});
            }
        }
        if (use_span && compressed(id)) open(id, r - l);
        int left = node[id].left, right = node[id].right, mid = l + (r - l) / 2;
        left = a < mid ? update_node<point, use_span>(left, a, b, l, mid, op, carry) : attach(left, carry);
        right = mid < b ? update_node<point, use_span>(right, a, b, mid, r, op, carry) : attach(right, carry);
        return make_parent(left, right);
    }

    template<bool use_span>
    int copy_node(int dst, int src, int a, int b, int l, int r, Action d, Action s) {
        if (dst == src && !d.active && !s.active) return dst;
        if (a <= l && r <= b) return attach(src, s);
        dst = descend(dst, d);
        src = descend(src, s);
        if constexpr (use_span) {
            if (compressed(src)) {
                const auto &z = spans[node[src].left];
                int k = l + z.pos();
                if (b <= k || a >= k) {
                    inherit(s, b <= k ? z.left() : z.right());
                    src = z.id();
                } else open(src, r - l);
            }
            if (compressed(dst)) {
                const auto &z = spans[node[dst].left];
                int k = l + z.pos();
                if (!d.active && !s.active && src == z.id() &&
                    ((b <= k && !z.left().active) || (a >= k && !z.right().active))) return dst;
                if ((a <= l && k <= b) || (b >= r && a <= k)) {
                    inherit(d, a <= l ? z.right() : z.left());
                    dst = z.id();
                } else open(dst, r - l);
            }
            if (simple(a, b, l, r) && dst < initial && src < initial) {
                return split(dst, a, b, l, r, d, s);
            }
        }
        int dl = node[dst].left, dr = node[dst].right, mid = l + (r - l) / 2;
        int sl = node[src].left, sr = node[src].right;
        int left = a < mid ? copy_node<use_span>(dl, sl, a, b, l, mid, d, s) : attach(dl, d);
        int right = mid < b ? copy_node<use_span>(dr, sr, a, b, mid, r, d, s) : attach(dr, d);
        if (!d.active && left == dl && right == dr) return dst;
        return make_parent(left, right);
    }

    template<bool Prefix>
    T initial_end(int v, int k, int len) const {
        T x = M::e();
        while (k > 0 && k < len) {
            int m = len / 2, a = v - 2 * (len - m), b = v - 1;
            if (k < m || (k == m && Prefix)) {
                if constexpr (!Prefix) x = M::f(node[b].val, x);
                v = a;
                len = m;
            } else {
                if constexpr (Prefix) x = M::f(x, node[a].val);
                v = b;
                len -= m;
                k -= m;
            }
        }
        if constexpr (Prefix) return M::f(x, node[v].val);
        else return M::f(node[v].val, x);
    }

    T initial_range(int v, int a, int b, int len) const {
        if (initial == 1) return node[0].val;
        while (a || b < len) {
            int m = len / 2, l = v - 2 * (len - m), r = v - 1;
            if (b <= m) v = l, len = m;
            else if (a >= m) v = r, len -= m, a -= m, b -= m;
            else return M::f(initial_end<false>(l, a, m), initial_end<true>(r, b - m, len - m));
        }
        return node[v].val;
    }

    T query_node(int id, int a, int b, int l, int r, Action carry) const {
        for (;;) {
            id = descend(id, carry);
            if (a <= l && r <= b) return carry.active ? M::g(node[id].val, carry.op) : node[id].val;
            if (id < initial) {
                T v = initial_range(id, max(a, l) - l, min(b, r) - l, r - l);
                return carry.active ? M::g(v, carry.op) : v;
            }
            if (compressed(id)) {
                const auto &s = spans[node[id].left];
                int k = l + s.pos();
                if (b <= k || a >= k) {
                    inherit(carry, b <= k ? s.left() : s.right());
                    id = s.id();
                } else {
                    auto left = carry;
                    inherit(left, s.left());
                    inherit(carry, s.right());
                    return M::f(query_node(s.id(), a, k, l, r, left), query_node(s.id(), k, b, l, r, carry));
                }
                continue;
            }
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
