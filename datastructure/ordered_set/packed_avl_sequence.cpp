#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_PACKED_AVL_SEQUENCE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_PACKED_AVL_SEQUENCE_CPP

template<class M>
class PackedAVLSequence {
    using T = typename M::T;
    using L = typename M::L;
    static constexpr int width = 64;
    struct Node {
        int child[2], size, height;
        bool rev = false, dirty = false;
        T sum;
        L lazy;
    };
    vector<Node> tree;
    vector<array<T, width + 1>> data;
    vector<int> spare, vacant;
    int root = -1;

    int allocate() {
        if (spare.empty()) {
            tree.emplace_back();
            return int(tree.size()) - 1;
        }
        int v = spare.back();
        spare.pop_back();
        tree[v].rev = tree[v].dirty = false;
        return v;
    }

    auto& block(int v) { return data[tree[v].child[0]]; }

    int leaf() {
        int v = allocate();
        tree[v].height = tree[v].size = 0;
        if (vacant.empty()) {
            tree[v].child[0] = data.size();
            data.emplace_back();
        } else {
            tree[v].child[0] = vacant.back();
            vacant.pop_back();
        }
        tree[v].sum = M::e();
        return v;
    }

    void release(int v) {
        if (!tree[v].height) vacant.push_back(tree[v].child[0]);
        spare.push_back(v);
    }

    T product(int v, int l, int r) {
        auto& a = block(v);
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

    int pull(int v) {
        auto& p = tree[v];
        const auto &a = tree[p.child[0]], &b = tree[p.child[1]];
        p.height = 1 + max(a.height, b.height);
        p.size = a.size + b.size;
        p.sum = M::f(a.sum, b.sum);
        return v;
    }

    int branch(int a, int b) {
        int v = allocate();
        tree[v].child[0] = a;
        tree[v].child[1] = b;
        return pull(v);
    }

    void mark(int v, const L& f) {
        auto& p = tree[v];
        p.sum = M::g(p.sum, f);
        if (p.size == 1) {
            block(v)[0] = p.sum;
            return;
        }
        p.lazy = p.dirty ? M::h(p.lazy, f) : f;
        p.dirty = true;
    }

    void push(int v) {
        auto& p = tree[v];
        if (!p.rev && !p.dirty) return;
        if (p.height) {
            if (p.rev) {
                swap(p.child[0], p.child[1]);
                for (int c : p.child) tree[c].rev ^= true;
            }
            if (p.dirty)
                for (int c : p.child) mark(c, p.lazy);
        } else {
            auto& a = block(v);
            if (p.rev) std::reverse(a.begin(), a.begin() + p.size);
            if (p.dirty)
                for (int i = 0; i < p.size; ++i) a[i] = M::g(a[i], p.lazy);
        }
        p.rev = p.dirty = false;
    }

    int rotate(int v, int d) {
        int u = tree[v].child[d];
        push(u);
        tree[v].child[d] = tree[u].child[d ^ 1];
        tree[u].child[d ^ 1] = pull(v);
        return pull(u);
    }

    int balance(int v) {
        auto& p = tree[v];
        int diff = tree[p.child[0]].height - tree[p.child[1]].height;
        if (-1 <= diff && diff <= 1) return pull(v);
        int d = diff < 0, u = p.child[d];
        push(u);
        if (tree[tree[u].child[d]].height < tree[tree[u].child[d ^ 1]].height)
            p.child[d] = rotate(u, d ^ 1);
        return rotate(v, d);
    }

    int join(int a, int b) {
        if (a < 0) return b;
        if (b < 0) return a;
        int diff = tree[a].height - tree[b].height;
        if (diff > 1) {
            push(a);
            tree[a].child[1] = join(tree[a].child[1], b);
            return balance(a);
        }
        if (diff < -1) {
            push(b);
            tree[b].child[0] = join(a, tree[b].child[0]);
            return balance(b);
        }
        if (!tree[a].height && !tree[b].height && tree[a].size + tree[b].size <= width) {
            push(a);
            push(b);
            copy_n(block(b).begin(), tree[b].size, block(a).begin() + tree[a].size);
            tree[a].size += tree[b].size;
            tree[a].sum = M::f(tree[a].sum, tree[b].sum);
            release(b);
            return a;
        }
        return branch(a, b);
    }

    int cut(int v, int k) {
        int u = leaf();
        tree[u].size = tree[v].size - k;
        copy_n(block(v).begin() + k, tree[u].size, block(u).begin());
        tree[v].size = k;
        tree[v].sum = product(v, 0, k);
        tree[u].sum = product(u, 0, tree[u].size);
        return u;
    }

    pair<int, int> split(int v, int k) {
        if (!k) return {-1, v};
        if (k == tree[v].size) return {v, -1};
        push(v);
        if (!tree[v].height) return {v, cut(v, k)};
        int a = tree[v].child[0], b = tree[v].child[1];
        release(v);
        int m = tree[a].size;
        if (k < m) {
            auto [l, r] = split(a, k);
            return {l, join(r, b)};
        }
        if (k == m) return {a, b};
        auto [l, r] = split(b, k - m);
        return {join(a, l), r};
    }

    int remove_at(int v, int k) {
        push(v);
        if (!tree[v].height) {
            auto& p = tree[v];
            if (p.size == 1) {
                release(v);
                return -1;
            }
            auto a = block(v).begin();
            std::move(a + k + 1, a + p.size, a + k);
            p.sum = product(v, 0, --p.size);
            return v;
        }
        int m = tree[tree[v].child[0]].size;
        int d = k >= m;
        int u = remove_at(tree[v].child[d], d ? k - m : k);
        if (u < 0) {
            int other = tree[v].child[d ^ 1];
            release(v);
            return other;
        }
        tree[v].child[d] = u;
        return balance(v);
    }

    template<bool update>
    T range(int v, int l, int r, const L* f) {
        auto& p = tree[v];
        if (l == 0 && r == p.size) {
            if constexpr (update) mark(v, *f);
            return p.sum;
        }
        push(v);
        if (!p.height) {
            if constexpr (update) {
                auto& a = block(v);
                for (int i = l; i < r; ++i) a[i] = M::g(a[i], *f);
                p.sum = product(v, 0, p.size);
                return p.sum;
            } else {
                return product(v, l, r);
            }
        }
        int a = p.child[0], b = p.child[1], m = tree[a].size;
        if constexpr (update) {
            if (l < m) range<true>(a, l, min(r, m), f);
            if (m < r) range<true>(b, max(0, l - m), r - m, f);
            return p.sum = M::f(tree[a].sum, tree[b].sum);
        } else {
            if (r <= m) return range<false>(a, l, r, f);
            if (l >= m) return range<false>(b, l - m, r - m, f);
            return M::f(range<false>(a, l, m, f), range<false>(b, 0, r - m, f));
        }
    }

    int build(const vector<T>& a, int l, int r) {
        if (r - l > width) {
            int m = l + (r - l) / 2;
            int left = build(a, l, m);
            return branch(left, build(a, m, r));
        }
        int v = leaf();
        tree[v].size = r - l;
        copy(a.begin() + l, a.begin() + r, block(v).begin());
        tree[v].sum = product(v, 0, r - l);
        return v;
    }

    void collect(int v, vector<T>& a) {
        push(v);
        if (tree[v].height) {
            collect(tree[v].child[0], a);
            collect(tree[v].child[1], a);
        } else {
            auto it = block(v).begin();
            a.insert(a.end(), it, it + tree[v].size);
        }
    }

    void compact() {
        if ((data.size() - vacant.size()) * width <= 4ULL * size() + 8 * width) return;
        auto a = to_vector();
        tree.clear();
        data.clear();
        spare.clear();
        vacant.clear();
        root = build(a, 0, a.size());
    }

public:
    PackedAVLSequence() = default;
    explicit PackedAVLSequence(const vector<T>& a) {
        if (a.empty()) return;
        reserve(a.size());
        root = build(a, 0, a.size());
    }

    void reserve(int n) {
        int cap = 2 * (n / width + 1);
        tree.reserve(2 * cap);
        data.reserve(cap);
    }

    int size() const { return root < 0 ? 0 : tree[root].size; }

    void insert(int k, const T& value) {
        if (root < 0) root = leaf();
        struct Step { int parent, side; };
        Step path[64];
        int depth = 0, v = root;
        while (tree[v].height) {
            push(v);
            auto& p = tree[v];
            ++p.size;
            p.sum = M::f(p.sum, value);
            int m = tree[p.child[0]].size;
            int d = k >= m;
            path[depth++] = {v, d};
            if (d) k -= m;
            v = p.child[d];
        }
        push(v);
        auto a = block(v).begin();
        auto& p = tree[v];
        move_backward(a + k, a + p.size, a + p.size + 1);
        a[k] = value;
        if (++p.size <= width) {
            p.sum = M::f(p.sum, value);
            return;
        }
        int u = branch(v, cut(v, width / 2));
        while (depth) {
            auto [parent, d] = path[--depth];
            tree[parent].child[d] = u;
            u = balance(parent);
        }
        root = u;
    }

    void erase(int k) {
        root = remove_at(root, k);
        compact();
    }

    void reverse(int l, int r) {
        if (r - l <= 1) return;
        if (!l && r == size()) {
            tree[root].rev ^= true;
            return;
        }
        if (!tree[root].height) {
            push(root);
            auto a = block(root).begin();
            std::reverse(a + l, a + r);
            return;
        }
        auto [a, bc] = split(root, l);
        auto [b, c] = split(bc, r - l);
        tree[b].rev ^= true;
        root = join(join(a, b), c);
        compact();
    }

    void apply(int l, int r, const L& f) {
        if (l < r) range<true>(root, l, r, &f);
    }

    T fold(int l, int r) {
        return l == r ? M::e() : range<false>(root, l, r, nullptr);
    }

    vector<T> to_vector() {
        vector<T> a;
        a.reserve(size());
        if (root >= 0) collect(root, a);
        return a;
    }
};

#endif

/**
 * @brief 動的列（ブロック AVL 木）
 */
