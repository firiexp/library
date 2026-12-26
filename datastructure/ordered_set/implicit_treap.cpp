#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_IMPLICIT_TREAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_IMPLICIT_TREAP_CPP

template <class M, bool commutative = false>
struct ImplicitTreap {
    using T = typename M::T;
    using L = typename M::L;

private:
    struct OrderedNode {
        int l, r, sz, lsz;
        unsigned pri;
        bool rev, has_lazy;
        T val, sum, rsum;
        L lazy;

        OrderedNode(unsigned pri, const T &val)
            : l(-1), r(-1), sz(1), lsz(0), pri(pri), rev(false), has_lazy(false),
              val(val), sum(val), rsum(val), lazy(M::l()) {}
    };

    struct CommutativeNode {
        int l, r, sz, lsz;
        unsigned pri;
        bool rev, has_lazy;
        T val, sum;
        L lazy;

        CommutativeNode(unsigned pri, const T &val)
            : l(-1), r(-1), sz(1), lsz(0), pri(pri), rev(false), has_lazy(false),
              val(val), sum(val), lazy(M::l()) {}
    };

    static constexpr int block_size = 32;
    static constexpr unsigned leaf_priority = ~0u;
    vector<vector<T>> blocks;

public:
    using Node = conditional_t<commutative, CommutativeNode, OrderedNode>;

    int root;
    vector<Node> nodes;
    vector<int> free_nodes;
    unsigned long long rng_state;

    ImplicitTreap() : root(-1), rng_state(0x123456789abcdef0ull) {}

    explicit ImplicitTreap(const vector<T> &v) : ImplicitTreap() {
        reserve((int)v.size());
        build_linear(v);
    }

    int size() const {
        return root == -1 ? 0 : nodes[root].sz;
    }

    bool empty() const {
        return root == -1;
    }

    void reserve(int capacity) {
        assert(capacity >= 0);
        if constexpr (commutative) {
            capacity = min(capacity, capacity / (block_size / 4) + block_size);
            blocks.reserve(capacity);
        }
        nodes.reserve(capacity);
        free_nodes.reserve(capacity);
    }

    T all_fold() const {
        return root == -1 ? M::e() : nodes[root].sum;
    }

    void insert(int k, const T &x) {
        assert(0 <= k && k <= size());
        root = insert_node(root, k, priority(), x);
    }

    void push_front(const T &x) {
        insert(0, x);
    }

    void push_back(const T &x) {
        insert(size(), x);
    }

    T erase(int k) {
        assert(0 <= k && k < size());
        return erase_node(root, k);
    }

    T pop_front() {
        return erase(0);
    }

    T pop_back() {
        return erase(size() - 1);
    }

    T get(int k) {
        assert(0 <= k && k < size());
        int v = root;
        while (true) {
            if (packed(v)) {
                auto &a = nodes[v];
                T x = blocks[v][a.rev ? a.sz - 1 - k : k];
                return a.has_lazy ? M::g(x, a.lazy) : x;
            }
            push(v);
            int left_size = nodes[v].lsz;
            if (k == left_size) return nodes[v].val;
            if (k < left_size) v = nodes[v].l;
            else {
                k -= left_size + 1;
                v = nodes[v].r;
            }
        }
    }

    vector<T> to_vector() {
        vector<T> result;
        result.reserve(size());
        vector<int> stack;
        int v = root;
        while (v != -1 || !stack.empty()) {
            while (v != -1) {
                push(v);
                stack.push_back(v);
                v = nodes[v].l;
            }
            v = stack.back();
            stack.pop_back();
            if (packed(v)) result.insert(result.end(), blocks[v].begin(), blocks[v].end());
            else result.push_back(nodes[v].val);
            v = nodes[v].r;
        }
        return result;
    }

    void set(int k, const T &x) {
        assert(0 <= k && k < size());
        set_node(root, k, x);
    }

    void apply(int l, int r, const L &x) {
        assert(0 <= l && l <= r && r <= size());
        apply_range(root, l, r, x);
    }

    void reverse(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        if (r - l <= 1) return;
        reverse_node(root, l, r);
    }

    void move_range(int l, int r, int k) {
        assert(0 <= l && l <= r && r <= size());
        assert(0 <= k && k <= size() - (r - l));
        if (l == r || k == l) return;
        if (k < l) rotate_node(root, k, l, r);
        else rotate_node(root, l, r, k + (r - l));
    }

    T fold(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        return fold_node(root, l, r);
    }

    pair<T, T> fold_both(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        return fold_both_node(root, l, r);
    }

    template<class F>
    int search_right(int l, F cond) {
        assert(0 <= l && l <= size());
        if (l == size()) return l;
        T val = M::e();
        return search_right_node(root, l, val, cond);
    }

    template<class F>
    int search_left(int r, F cond) {
        assert(0 <= r && r <= size());
        if (r == 0) return 0;
        T val = M::e();
        return search_left_node(root, r, val, cond);
    }

private:
    bool packed(int v) const {
        return commutative && nodes[v].pri == leaf_priority;
    }

    T product(int v, int l, int r) const {
        const auto &a = blocks[v];
        T x = a[l++];
        if (l == r) return x;
        T y = a[l++];
        for (; l + 1 < r; l += 2) {
            x = M::f(x, a[l]);
            y = M::f(y, a[l + 1]);
        }
        if (l < r) x = M::f(x, a[l]);
        return M::f(x, y);
    }

    void refresh(int v) {
        auto &b = blocks[v];
        int n = b.size();
        if (b.capacity() > 4 * block_size && b.capacity() > 4 * b.size()) vector<T>(b).swap(b);
        nodes[v].sz = n;
        nodes[v].sum = product(v, 0, n);
    }

    int shrink(int v) {
        if (blocks[v].empty()) {
            recycle_node(v);
            return -1;
        }
        refresh(v);
        return v;
    }

    int descend(int v) {
#if defined(__GNUC__) || defined(__clang__)
        if (nodes[v].l != -1) __builtin_prefetch(&nodes[nodes[v].l]);
        if (nodes[v].r != -1) __builtin_prefetch(&nodes[nodes[v].r]);
#endif
        push(v);
        return nodes[v].lsz;
    }

    pair<int, int> exchange_suffix(int a, int i, int b, int j) {
        if (!i && !j) return {b, a};
        if ((a == -1 || i == nodes[a].sz) && (b == -1 || j == nodes[b].sz)) return {a, b};
        bool flip = a == -1 || (b != -1 && nodes[b].pri < nodes[a].pri);
        if (flip) {
            swap(a, b);
            swap(i, j);
        }
        int k = descend(a);
        if (packed(a) && b == -1) {
            b = new_node(leaf_priority, blocks[a][i]);
            blocks[b].assign(blocks[a].begin() + i, blocks[a].end());
            refresh(b);
            blocks[a].erase(blocks[a].begin() + i, blocks[a].end());
            refresh(a);
        } else if (packed(a)) {
            push(b);
            auto &x = blocks[a], &y = blocks[b];
            int n = min(nodes[a].sz - i, nodes[b].sz - j);
            swap_ranges(x.begin() + i, x.begin() + i + n, y.begin() + j);
            i += n;
            j += n;
            if (i < nodes[a].sz) {
                y.insert(y.end(), x.begin() + i, x.end());
                x.erase(x.begin() + i, x.end());
            } else if (j < nodes[b].sz) {
                x.insert(x.end(), y.begin() + j, y.end());
                y.erase(y.begin() + j, y.end());
            }
            a = shrink(a);
            b = shrink(b);
        } else if (i <= k) {
            auto [x, y] = exchange_suffix(nodes[a].l, i, b, j);
            nodes[a].l = y;
            pull(a);
            b = a;
            a = x;
        } else {
            auto [x, y] = exchange_suffix(nodes[a].r, i - k - 1, b, j);
            nodes[a].r = x;
            pull(a);
            b = y;
        }
        if (flip) swap(a, b);
        return {a, b};
    }

    void reverse_node(int v, int l, int r) {
        if (l == 0 && r == nodes[v].sz) return toggle(v);
        if (packed(v)) {
            auto &a = blocks[v];
            if (nodes[v].rev) std::reverse(a.end() - r, a.end() - l);
            else std::reverse(a.begin() + l, a.begin() + r);
            return;
        }
        int mid = descend(v);
        if (r <= mid) reverse_node(nodes[v].l, l, r);
        else if (mid < l) reverse_node(nodes[v].r, l - mid - 1, r - mid - 1);
        else {
            toggle(nodes[v].r);
            auto [x, y] = exchange_suffix(nodes[v].l, l, nodes[v].r, nodes[v].sz - r);
            toggle(y);
            nodes[v].l = x;
            nodes[v].r = y;
            if constexpr (commutative) nodes[v].lsz = l + (r - mid - 1);
        }
        if constexpr (!commutative) pull(v);
    }

    void rotate_node(int v, int l, int m, int r) {
        if (packed(v)) {
            auto &a = blocks[v];
            if (nodes[v].rev) std::rotate(a.end() - r, a.end() - m, a.end() - l);
            else std::rotate(a.begin() + l, a.begin() + m, a.begin() + r);
            return;
        }
        int p = descend(v);
        if (r <= p) rotate_node(nodes[v].l, l, m, r);
        else if (p < l) rotate_node(nodes[v].r, l - p - 1, m - p - 1, r - p - 1);
        else {
            int i = p < m ? l : m;
            int j = (p < m ? m : r) - p - 1;
            auto [a, b] = exchange_suffix(nodes[v].l, i, nodes[v].r, j);
            int k = p < m ? l + (r - m) : l;
            auto [x, y] = exchange_suffix(a, k, b, j);
            nodes[v].l = x;
            nodes[v].r = y;
            if constexpr (commutative) nodes[v].lsz = p + (k - i);
        }
        if constexpr (!commutative) pull(v);
    }

    int insert_node(int v, int k, unsigned pri, const T &x) {
        if (v == -1) {
            int u = new_node(pri, x);
            if (packed(u)) blocks[u].push_back(x);
            return u;
        }
        if (pri < nodes[v].pri) {
            auto [a, b] = split(v, k);
            int u = new_node(pri, x);
            nodes[u].l = a;
            nodes[u].r = b;
            pull(u);
            return u;
        }
        int left = descend(v);
        ++nodes[v].sz;
        if (packed(v)) {
            blocks[v].insert(blocks[v].begin() + k, x);
        } else {
            nodes[v].lsz += k <= left;
            if (k <= left) nodes[v].l = insert_node(nodes[v].l, k, pri, x);
            else nodes[v].r = insert_node(nodes[v].r, k - left - 1, pri, x);
        }
        if constexpr (commutative) nodes[v].sum = M::f(nodes[v].sum, x);
        else pull_value(v);
        return v;
    }

    T erase_node(int &v, int k) {
        int left_size = descend(v);
        if (packed(v)) {
            auto &b = blocks[v];
            T res = std::move(b[k]);
            b.erase(b.begin() + k);
            v = shrink(v);
            return res;
        }
        if (k == left_size) {
            int x = v;
            T res = nodes[v].val;
            v = merge(nodes[v].l, nodes[v].r);
            recycle_node(x);
            return res;
        }
        --nodes[v].sz;
        nodes[v].lsz -= k < left_size;
        T res;
        if (k < left_size) {
            int child = nodes[v].l;
            res = erase_node(child, k);
            nodes[v].l = child;
        } else {
            int child = nodes[v].r;
            res = erase_node(child, k - left_size - 1);
            nodes[v].r = child;
        }
        pull_value(v);
        return res;
    }

    template<class F>
    int search_right_node(int v, int l, T &val, F &cond) {
        if (v == -1) return 0;
        if (l == 0) {
            T next = M::f(val, nodes[v].sum);
            if (cond(next)) {
                val = std::move(next);
                return nodes[v].sz;
            }
        }
        int left_size = descend(v);
        if (packed(v)) {
            for (int i = l; i < nodes[v].sz; ++i) {
                T next = M::f(val, blocks[v][i]);
                if (!cond(next)) return i;
                val = std::move(next);
            }
            return nodes[v].sz;
        }
        if (l < left_size) {
            int r = search_right_node(nodes[v].l, l, val, cond);
            if (r < left_size) return r;
        }
        if (l <= left_size) {
            T next = M::f(val, nodes[v].val);
            if (!cond(next)) return left_size;
            val = std::move(next);
        }
        return left_size + 1 + search_right_node(nodes[v].r, max(0, l - left_size - 1), val, cond);
    }

    template<class F>
    int search_left_node(int v, int r, T &val, F &cond) {
        if (v == -1) return 0;
        if (r == nodes[v].sz) {
            T next = M::f(nodes[v].sum, val);
            if (cond(next)) {
                val = std::move(next);
                return 0;
            }
        }
        int left_size = descend(v);
        if (packed(v)) {
            for (int i = r; i > 0; --i) {
                T next = M::f(blocks[v][i - 1], val);
                if (!cond(next)) return i;
                val = std::move(next);
            }
            return 0;
        }
        if (left_size + 1 < r) {
            int l = search_left_node(nodes[v].r, r - left_size - 1, val, cond);
            if (l > 0) return left_size + 1 + l;
        }
        if (left_size < r) {
            T next = M::f(nodes[v].val, val);
            if (!cond(next)) return left_size + 1;
            val = std::move(next);
        }
        return search_left_node(nodes[v].l, min(r, left_size), val, cond);
    }

    void apply_range(int v, int l, int r, const L &x) {
        if (l == r) return;
        if (l == 0 && r == nodes[v].sz) {
            apply_node(v, x);
            return;
        }
        if (packed(v)) {
            auto &a = nodes[v];
            if (a.rev) {
                swap(l, r);
                l = a.sz - l;
                r = a.sz - r;
            }
            auto update = [&](int i, int j, const L &z) {
                auto &b = blocks[v];
                for (; i < j; ++i) b[i] = M::g(b[i], z);
            };
            if (a.has_lazy) {
                update(0, l, a.lazy);
                update(l, r, M::h(a.lazy, x));
                update(r, a.sz, a.lazy);
                a.has_lazy = false;
            } else update(l, r, x);
            return refresh(v);
        }
        int left_size = descend(v);
        if (l < left_size) apply_range(nodes[v].l, l, min(r, left_size), x);
        if (l <= left_size && left_size < r) nodes[v].val = M::g(nodes[v].val, x);
        if (left_size + 1 < r) {
            apply_range(nodes[v].r, max(0, l - left_size - 1), r - left_size - 1, x);
        }
        pull_value(v);
    }

    void set_node(int v, int k, const T &x) {
        int left_size = descend(v);
        if (packed(v)) {
            blocks[v][k] = x;
            return refresh(v);
        }
        if (k < left_size) set_node(nodes[v].l, k, x);
        else if (k == left_size) nodes[v].val = x;
        else set_node(nodes[v].r, k - left_size - 1, x);
        pull_value(v);
    }

    T fold_node(int v, int l, int r) {
        if (l == r) return M::e();
        if (l == 0 && r == nodes[v].sz) return nodes[v].sum;
        if (packed(v)) {
            const auto &a = nodes[v];
            T x = a.rev ? product(v, a.sz - r, a.sz - l) : product(v, l, r);
            return a.has_lazy ? M::g(x, a.lazy) : x;
        }
        int left_size = descend(v);
        if (r <= left_size) return fold_node(nodes[v].l, l, r);
        if (left_size < l) return fold_node(nodes[v].r, l - left_size - 1, r - left_size - 1);
        T res = nodes[v].val;
        if (l < left_size) res = M::f(fold_node(nodes[v].l, l, left_size), res);
        if (left_size + 1 < r) res = M::f(res, fold_node(nodes[v].r, 0, r - left_size - 1));
        return res;
    }

    pair<T, T> fold_both_node(int v, int l, int r) {
        if constexpr (commutative) {
            T value = fold_node(v, l, r);
            return {value, value};
        } else {
            if (l == r) return {M::e(), M::e()};
            const Node &node = nodes[v];
            if (l == 0 && r == node.sz) return {node.sum, node.rsum};
            int mid = descend(v);
            if (r <= mid) return fold_both_node(node.l, l, r);
            if (mid < l) return fold_both_node(node.r, l - mid - 1, r - mid - 1);
            pair<T, T> res{node.val, node.val};
            if (l < mid) {
                auto left = fold_both_node(node.l, l, mid);
                res.first = M::f(left.first, res.first);
                res.second = M::f(res.second, left.second);
            }
            if (mid + 1 < r) {
                auto right = fold_both_node(node.r, 0, r - mid - 1);
                res.first = M::f(res.first, right.first);
                res.second = M::f(right.second, res.second);
            }
            return res;
        }
    }

    unsigned priority() {
        rng_state ^= rng_state << 7;
        rng_state ^= rng_state >> 9;
        unsigned p = rng_state;
        return commutative && p > (~0u / block_size) ? leaf_priority : p;
    }

    int new_node(unsigned pri, const T &x) {
        int v;
        if (free_nodes.empty()) {
            v = nodes.size();
            nodes.emplace_back(pri, x);
            if constexpr (commutative) blocks.emplace_back();
        } else {
            v = free_nodes.back();
            free_nodes.pop_back();
            nodes[v] = Node(pri, x);
        }
        return v;
    }

    void recycle_node(int x) {
        if (packed(x)) {
            if (blocks[x].capacity() > 4 * block_size) vector<T>().swap(blocks[x]);
            else blocks[x].clear();
        }
        free_nodes.push_back(x);
    }

    void build_linear(const vector<T> &v) {
        int top = -1, last = -1;
        auto close = [&](int right) {
            int x = top;
            top = nodes[x].r;
            nodes[x].r = right;
            pull(x);
            return x;
        };
        int n = v.size(), first = 0;
        for (int i = 0;; ++i) {
            unsigned pri = i == n ? 0 : priority();
            if (commutative && pri == leaf_priority) continue;
            if (first < i) {
                last = new_node(leaf_priority, v[first]);
                blocks[last].assign(v.begin() + first, v.begin() + i);
                refresh(last);
            }
            if (i == n) break;
            first = i + 1;
            int cur = new_node(pri, v[i]);
            while (top != -1 && nodes[top].pri > pri) last = close(last);
            nodes[cur].l = last;
            nodes[cur].r = top;
            top = cur;
            last = -1;
        }
        while (top != -1) last = close(last);
        root = last;
    }

    void apply_node(int x, const L &lazy) {
        if (x == -1) return;
        Node &node = nodes[x];
        if (node.sz == 1) {
            if (packed(x)) {
                node.sum = M::g(node.sum, lazy);
                blocks[x][0] = node.sum;
                return;
            }
            node.val = M::g(node.val, lazy);
            node.sum = node.val;
            if constexpr (!commutative) node.rsum = node.val;
            return;
        }
        node.sum = M::g(node.sum, lazy);
        if constexpr (!commutative) node.rsum = M::g(node.rsum, lazy);
        if (node.has_lazy) node.lazy = M::h(node.lazy, lazy);
        else {
            node.lazy = lazy;
            node.has_lazy = true;
        }
    }

    void toggle(int x) {
        if (x == -1) return;
        Node &node = nodes[x];
        if (node.sz == 1) return;
        if constexpr (!commutative) swap(node.sum, node.rsum);
        node.rev ^= 1;
    }

    void push(int x) {
        Node &node = nodes[x];
        if (packed(x)) {
            auto &b = blocks[x];
            if (node.rev) std::reverse(b.begin(), b.end());
            if (node.has_lazy) for (auto &&y : b) y = M::g(y, node.lazy);
            node.rev = node.has_lazy = false;
            return;
        }
        if (node.rev) {
            swap(node.l, node.r);
            node.lsz = node.sz - 1 - node.lsz;
            toggle(node.l);
            toggle(node.r);
            node.rev = false;
        }
        if (node.has_lazy) {
            node.val = M::g(node.val, node.lazy);
            apply_node(node.l, node.lazy);
            apply_node(node.r, node.lazy);
            node.has_lazy = false;
        }
    }

    void pull_value(int x) {
        Node &node = nodes[x];
        int l = node.l, r = node.r;
        T sum = node.val;
        if (l != -1) sum = M::f(nodes[l].sum, sum);
        if (r != -1) sum = M::f(sum, nodes[r].sum);
        if constexpr (!commutative) {
            T back = node.val;
            if (r != -1) back = M::f(nodes[r].rsum, back);
            if (l != -1) back = M::f(back, nodes[l].rsum);
            node.rsum = std::move(back);
        }
        node.sum = std::move(sum);
    }

    void pull(int x) {
        pull_value(x);
        Node &node = nodes[x];
        int l = node.l, r = node.r;
        node.lsz = l == -1 ? 0 : nodes[l].sz;
        node.sz = 1 + node.lsz + (r == -1 ? 0 : nodes[r].sz);
    }

    int merge(int a, int b) {
        return a == -1 ? b : exchange_suffix(a, nodes[a].sz, b, 0).first;
    }

    pair<int, int> split(int x, int k) {
        return exchange_suffix(x, k, -1, 0);
    }
};

#endif

/**
 * @brief Implicit Treap
 */
