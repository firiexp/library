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
        nodes.reserve(capacity);
        free_nodes.reserve(capacity);
    }

    T all_fold() const {
        return root == -1 ? M::e() : nodes[root].sum;
    }

    void insert(int k, const T &x) {
        assert(0 <= k && k <= size());
        int v = new_node(x);
        root = insert_node(root, k, v);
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
            result.push_back(nodes[v].val);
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
        auto [a, b, c] = split3(root, l, r);
        if (k < l) {
            auto [d, e] = split(a, k);
            root = merge(merge(d, b), merge(e, c));
        } else {
            auto [d, e] = split(c, k - l);
            root = merge(merge(a, d), merge(b, e));
        }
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
    int descend(int v) {
#if defined(__GNUC__) || defined(__clang__)
        if (nodes[v].l != -1) __builtin_prefetch(&nodes[nodes[v].l]);
        if (nodes[v].r != -1) __builtin_prefetch(&nodes[nodes[v].r]);
#endif
        push(v);
        return nodes[v].lsz;
    }

    void reverse_node(int v, int l, int r) {
        if (l == 0 && r == nodes[v].sz) return toggle(v);
        int mid = descend(v);
        if (r <= mid) reverse_node(nodes[v].l, l, r);
        else if (mid < l) reverse_node(nodes[v].r, l - mid - 1, r - mid - 1);
        else {
            auto [a, b] = split(nodes[v].l, l);
            auto [c, d] = split(nodes[v].r, r - mid - 1);
            toggle(b);
            toggle(c);
            nodes[v].l = merge(a, c);
            nodes[v].r = merge(b, d);
            if constexpr (commutative) nodes[v].lsz = l + (r - mid - 1);
        }
        if constexpr (!commutative) pull(v);
    }

    int insert_node(int v, int k, int x) {
        if (v == -1) return x;
        if (nodes[x].pri < nodes[v].pri) {
            auto [a, b] = split(v, k);
            nodes[x].l = a;
            nodes[x].r = b;
            pull(x);
            return x;
        }
        int left_size = descend(v);
        ++nodes[v].sz;
        nodes[v].lsz += k <= left_size;
        if (k <= left_size) nodes[v].l = insert_node(nodes[v].l, k, x);
        else nodes[v].r = insert_node(nodes[v].r, k - left_size - 1, x);
        pull_value(v);
        return v;
    }

    T erase_node(int &v, int k) {
        int left_size = descend(v);
        Node &node = nodes[v];
        if (k == left_size) {
            int x = v;
            T res = node.val;
            v = merge(node.l, node.r);
            recycle_node(x);
            return res;
        }
        --node.sz;
        node.lsz -= k < left_size;
        T res = k < left_size ? erase_node(node.l, k) : erase_node(node.r, k - left_size - 1);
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
        if (k < left_size) set_node(nodes[v].l, k, x);
        else if (k == left_size) nodes[v].val = x;
        else set_node(nodes[v].r, k - left_size - 1, x);
        pull_value(v);
    }

    T fold_node(int v, int l, int r) {
        if (l == r) return M::e();
        if (l == 0 && r == nodes[v].sz) return nodes[v].sum;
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

    unsigned next_rand() {
        rng_state ^= rng_state << 7;
        rng_state ^= rng_state >> 9;
        return static_cast<unsigned>(rng_state);
    }

    int new_node(const T &x) {
        unsigned pri = next_rand();
        if (!free_nodes.empty()) {
            int idx = free_nodes.back();
            free_nodes.pop_back();
            nodes[idx] = Node(pri, x);
            return idx;
        }
        nodes.emplace_back(pri, x);
        return (int)nodes.size() - 1;
    }

    void recycle_node(int x) {
        if (x != -1) free_nodes.push_back(x);
    }

    void build_linear(const vector<T> &v) {
        int top = -1;
        auto close = [&](int right) {
            int x = top;
            top = nodes[x].r;
            nodes[x].r = right;
            pull(x);
            return x;
        };
        for (const auto &value : v) {
            int cur = new_node(value), last = -1;
            while (top != -1 && nodes[top].pri > nodes[cur].pri) last = close(last);
            nodes[cur].l = last;
            nodes[cur].r = top;
            top = cur;
        }
        while (top != -1) root = close(root);
    }

    void apply_node(int x, const L &lazy) {
        if (x == -1) return;
        Node &node = nodes[x];
        if (node.sz == 1) {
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
        if (a == -1 || b == -1) return a == -1 ? b : a;
        if (nodes[a].pri < nodes[b].pri) {
            push(a);
            nodes[a].r = merge(nodes[a].r, b);
            pull(a);
            return a;
        }
        push(b);
        nodes[b].l = merge(a, nodes[b].l);
        pull(b);
        return b;
    }

    pair<int, int> split(int x, int k) {
        if (k == 0) return {-1, x};
        if (k == nodes[x].sz) return {x, -1};
        int left_size = descend(x);
        if (k <= left_size) {
            auto [a, b] = split(nodes[x].l, k);
            nodes[x].l = b;
            pull(x);
            return {a, x};
        }
        auto [a, b] = split(nodes[x].r, k - left_size - 1);
        nodes[x].r = a;
        pull(x);
        return {x, b};
    }

    tuple<int, int, int> split3(int x, int l, int r) {
        auto [a, bc] = split(x, l);
        auto [b, c] = split(bc, r - l);
        return {a, b, c};
    }
};

#endif

/**
 * @brief Implicit Treap
 */
