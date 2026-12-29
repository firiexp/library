#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_PACKED_AVL_SEQUENCE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_PACKED_AVL_SEQUENCE_CPP

template<class M>
class PackedAVLSequence {
    using T = typename M::T;
    using L = typename M::L;
    static constexpr int width = 64;
    static constexpr int path_capacity = 16 * sizeof(int);
    static constexpr int max_size = ~0U >> 1;

    struct Node {
        int child[2], size, pivot;
        T sum;
        L lazy;
        unsigned char height;
        bool rev = false, dirty = false;

        void orient(int& l, int& r) const {
            if (!rev) return;
            swap(l, r);
            l = size - l;
            r = size - r;
        }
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

    const auto& block(int v) const { return data[tree[v].child[0]]; }
    auto& block(int v) { return data[tree[v].child[0]]; }

    int leaf() {
        int v = allocate();
        tree[v].height = 0;
        tree[v].size = 0;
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

    T product(int v, int l, int r) const {
        assert(0 <= l && l < r && r <= tree[v].size);
        const auto& a = block(v);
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
        assert(!p.rev && !p.dirty && a.height <= b.height + 1 && b.height <= a.height + 1);
        p.height = 1 + max(a.height, b.height);
        p.size = a.size + b.size;
        p.pivot = a.size;
        p.sum = M::f(a.sum, b.sum);
        return v;
    }

    int link(int a, int b, int v) {
        tree[v].child[0] = a;
        tree[v].child[1] = b;
        return pull(v);
    }

    int branch(int a, int b) { return link(a, b, allocate()); }

    void mark(int v, const L& f) {
        auto& p = tree[v];
        p.sum = M::g(p.sum, f);
        p.lazy = p.dirty ? M::h(p.lazy, f) : f;
        p.dirty = true;
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    void distribute(int v) {
        auto& p = tree[v];
        for (int c : p.child) mark(c, p.lazy);
        p.dirty = false;
    }

    void propagate(int v) {
        auto& p = tree[v];
        if (p.rev) {
            swap(p.child[0], p.child[1]);
            p.pivot = p.size - p.pivot;
            for (int c : p.child) tree[c].rev ^= true;
            p.rev = false;
        }
        if (p.dirty) distribute(v);
    }

    void unpack(int v) {
        auto& p = tree[v];
        if (!p.rev && !p.dirty) return;
        auto& a = block(v);
        if (p.rev) {
            int h = p.size / 2;
            for (int i = 0; i < h; ++i) swap(a[i], a[p.size - 1 - i]);
        }
        if (p.dirty)
            for (int i = 0; i < p.size; ++i) a[i] = M::g(a[i], p.lazy);
        p.rev = p.dirty = false;
    }

    int balance(int v) {
        auto& p = tree[v];
        int diff = tree[p.child[0]].height - tree[p.child[1]].height;
        if (-1 <= diff && diff <= 1) return pull(v);
        return rotate(v, diff < 0);
    }

    int rotate(int v, int d) {
        auto& p = tree[v];
        int u = p.child[d];
        auto [a, b] = detach(u);
        auto& q = tree[u];
        int w = d ? a : b;
        q.child[d] = d ? b : a;
        if (tree[q.child[d]].height >= tree[w].height) {
            p.child[d] = w;
            q.child[d ^ 1] = pull(v);
            return pull(u);
        }
        auto [x, y] = detach(w);
        auto& s = tree[w];
        p.child[d] = d ? x : y;
        q.child[d ^ 1] = d ? y : x;
        s.child[d] = pull(u);
        s.child[d ^ 1] = pull(v);
        return pull(w);
    }

    int combine(int a, int b, int v) {
        unpack(a);
        unpack(b);
        copy_n(block(b).begin(), tree[b].size, block(a).begin() + tree[a].size);
        tree[a].size += tree[b].size;
        tree[a].sum = M::f(tree[a].sum, tree[b].sum);
        release(b);
        spare.push_back(v);
        return a;
    }

    pair<int, int> detach(int v) {
        auto& p = tree[v];
        int a = p.child[p.rev], b = p.child[!p.rev];
        tree[a].rev ^= p.rev;
        tree[b].rev ^= p.rev;
        if (p.dirty) distribute(v);
        p.rev = false;
        return {a, b};
    }

    template<int d>
    int attach(int a, int b, int v) {
        auto [left, right] = detach(a);
        int u = d ? right : left;
        tree[a].child[d ^ 1] = d ? left : right;
        if (tree[u].height > tree[b].height + 1) {
            tree[a].child[d] = attach<d>(u, b, v);
        } else {
            int l = d ? u : b, r = d ? b : u;
            if (!(tree[u].height | tree[b].height) && tree[u].size + tree[b].size <= width)
                tree[a].child[d] = combine(l, r, v);
            else tree[a].child[d] = link(l, r, v);
        }
        return balance(a);
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    int join(int a, int b, int v) {
        int ha = tree[a].height, hb = tree[b].height;
        if (ha > hb + 1) return attach<1>(a, b, v);
        if (hb > ha + 1) return attach<0>(b, a, v);
        if (!(ha | hb) && tree[a].size + tree[b].size <= width) return combine(a, b, v);
        return link(a, b, v);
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
        if (!tree[v].height) {
            unpack(v);
            return {v, cut(v, k)};
        }
        const auto& p = tree[v];
        int m = p.rev ? p.size - p.pivot : p.pivot;
        auto [a, b] = detach(v);
        if (k < m) {
            auto [l, r] = split(a, k);
            return {l, join(r, b, v)};
        }
        if (k > m) {
            auto [l, r] = split(b, k - m);
            return {join(a, l, v), r};
        }
        spare.push_back(v);
        return {a, b};
    }

    void prefetch([[maybe_unused]] const Node &p) const {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(&tree[p.child[0]]);
        __builtin_prefetch(&tree[p.child[1]]);
#endif
    }

    using Step = unsigned long long;

    int advance(int v, int &k, int &rev, Step *path, int &h, int side) {
        auto &p = tree[v];
        prefetch(p);
        if (p.dirty) distribute(v);
        rev ^= p.rev;
        p.rev = false;
        int m = p.pivot + ((p.size - p.pivot) - p.pivot) * rev;
        int d = k >= m;
        k -= d ? m : 0;
        unsigned out = side ^ d ^ 1;
        assert(h + 1 < path_capacity);
        int w = p.child[d ^ rev ^ 1];
        tree[w].rev ^= rev;
        path[++h] = (Step(2 * path_capacity - p.height - tree[w].height) << 33) | (Step(v) << 2) | (d << 1) | out;
        int child = p.child[d ^ rev];
        p.child[0] = w;
        return child;
    }

    int overfull(int a, int i, int b, int j) {
        int u = leaf();
        tree[u].size = tree[b].size - j;
        copy_n(block(b).begin() + j, tree[u].size, block(u).begin());
        tree[u].sum = product(u, 0, tree[u].size);
        tree[b].size = j;
        int n = tree[a].size - i;
        copy_n(block(a).begin() + i, n, block(b).begin() + j);
        tree[a].size = i;
        tree[b].size += n;
        tree[a].sum = product(a, 0, i);
        tree[b].sum = product(b, 0, j + n);
        return branch(a, u);
    }

    void exchange_leaves(int &a, int i, int &b, int j) {
        if (!i && !j) {
            swap(a, b);
            return;
        }
        unpack(a);
        unpack(b);
        int n = tree[a].size, m = tree[b].size;
        assert(0 <= i && i < n && 0 <= j && j < m);
        if (i + m - j > width) {
            a = overfull(a, i, b, j);
            return;
        }
        if (j + n - i > width) {
            b = overfull(b, j, a, i);
            return;
        }
        auto x = block(a).begin(), y = block(b).begin();
        int k = min(n - i, m - j);
        swap_ranges(x + i, x + i + k, y + j);
        if (i + k < n) copy(x + i + k, x + n, y + j + k);
        if (j + k < m) copy(y + j + k, y + m, x + i + k);
        tree[a].size = i + m - j;
        tree[b].size = j + n - i;
        tree[a].sum = product(a, 0, tree[a].size);
        tree[b].sum = product(b, 0, tree[b].size);
    }

    int exchange(int a, int i, int b, int j, int v) {
        Step x[path_capacity], y[path_capacity];
        x[0] = y[0] = 0;
        int h = 0, k = 0, ra = 0, rb = 1;
        while (tree[a].height && tree[b].height) {
            a = advance(a, i, ra, x, h, 0);
            b = advance(b, j, rb, y, k, 1);
        }
        while (tree[a].height) a = advance(a, i, ra, x, h, 0);
        while (tree[b].height) b = advance(b, j, rb, y, k, 1);
        tree[a].rev ^= ra;
        tree[b].rev ^= rb;
        exchange_leaves(a, i, b, j);
        int cur[] = {a, b};
        const Step *lpath = x + h, *rpath = y + k;
        while (*lpath | *rpath) {
            Step lhs = *lpath, rhs = *rpath;
            bool take = lhs >= rhs;
            Step z = take ? lhs : rhs;
            lpath -= take;
            rpath -= !take;
            int &u = cur[z & 1];
            int t = unsigned(z >> 2) & max_size;
            int d = z >> 1 & 1;
            int w = tree[t].child[0];
            unsigned diff = unsigned(u ^ w) & -unsigned(d);
            int l = u ^ diff, r = w ^ diff;
            [[maybe_unused]] int level = tree[t].height;
            u = join(l, r, t);
            assert(tree[u].height <= level + 1);
        }
        tree[cur[1]].rev ^= true;
        return join(cur[0], cur[1], v);
    }

    int reverse_range(int v, int l, int r) {
        if (!l && r == tree[v].size) {
            tree[v].rev ^= true;
            return v;
        }
        if (!tree[v].height) {
            tree[v].orient(l, r);
            auto ptr = block(v).begin();
            std::reverse(ptr + l, ptr + r);
            return v;
        }
        propagate(v);
        int a = tree[v].child[0], b = tree[v].child[1], m = tree[v].pivot;
        if (r <= m || l >= m) {
            int d = l >= m;
            int h = tree[tree[v].child[d]].height;
            int w = d ? reverse_range(b, l - m, r - m) : reverse_range(a, l, r);
            if (h != tree[w].height) return d ? join(a, w, v) : join(w, b, v);
            tree[v].child[d] = w;
            return v;
        }
        if (!l) {
            auto [x, y] = split(b, r - m);
            tree[a].rev ^= true;
            tree[x].rev ^= true;
            return join(x, join(a, y, allocate()), v);
        }
        if (r == tree[v].size) {
            auto [x, y] = split(a, l);
            tree[y].rev ^= true;
            tree[b].rev ^= true;
            return join(join(x, b, allocate()), y, v);
        }
        return exchange(a, l, b, tree[v].size - r, v);
    }

    T edge(int v, int k, int d) const {
        T x = M::e();
        for (;;) {
            const auto& p = tree[v];
            if (k == p.size) return M::f(x, p.sum);
            d ^= p.rev;
            if (!p.height) {
                int l = d ? p.size - k : 0;
                T y = product(v, l, l + k);
                return M::f(x, p.dirty ? M::g(y, p.lazy) : y);
            }
            prefetch(p);
            int a = p.child[d], m = d ? p.size - p.pivot : p.pivot;
            if (p.dirty) {
                T y = k <= m ? edge(a, k, d) : M::f(tree[a].sum, edge(p.child[d ^ 1], k - m, d));
                return M::f(x, M::g(y, p.lazy));
            }
            if (k > m) {
                x = M::f(x, tree[a].sum);
                k -= m;
                v = p.child[d ^ 1];
            } else {
                v = a;
            }
        }
    }

    T query(int v, int l, int r) const {
        for (;;) {
            const auto& p = tree[v];
            if (!l && r == p.size) return p.sum;
            p.orient(l, r);
            if (!p.height) {
                T x = product(v, l, r);
                return p.dirty ? M::g(x, p.lazy) : x;
            }
            int a = p.child[0], b = p.child[1], m = p.pivot;
            if (r <= m) {
                v = a;
            } else if (l >= m) {
                v = b;
                l -= m;
                r -= m;
            } else {
                T x = M::f(edge(a, m - l, 1), edge(b, r - m, 0));
                return p.dirty ? M::g(x, p.lazy) : x;
            }
            if (p.dirty) return M::g(query(v, l, r), p.lazy);
        }
    }

    void update_block(int v, int l, int r, const L &f, const L *old) {
        auto &a = block(v);
        auto &p = tree[v];
        if (old) {
            for (int i = 0; i < l; ++i) a[i] = M::g(a[i], *old);
            for (int i = r; i < p.size; ++i) a[i] = M::g(a[i], *old);
        }
        for (int i = l; i < r; ++i) a[i] = M::g(a[i], f);
        p.sum = product(v, 0, p.size);
    }

    void update_edge(int v, int k, bool back, const L &x, const L *old) {
        auto &p = tree[v];
        auto current = [&] { return old ? M::h(*old, x) : x; };
        if (k == p.size) return mark(v, current());
        if (p.height) prefetch(p);
        if (p.dirty) {
            if (old) p.lazy = M::h(p.lazy, *old);
            old = &p.lazy;
            p.dirty = false;
        }
        back ^= p.rev;
        if (!p.height) {
            int l = back ? p.size - k : 0;
            return update_block(v, l, l + k, current(), old);
        }
        int m = back ? p.size - p.pivot : p.pivot;
        int a = p.child[back], b = p.child[!back];
        if (k <= m) {
            if (old) mark(b, *old);
            update_edge(a, k, back, x, old);
        } else {
            mark(a, current());
            update_edge(b, k - m, back, x, old);
        }
        p.sum = M::f(tree[a].sum, tree[b].sum);
    }

    void update(int v, int l, int r, const L &f) {
        auto &p = tree[v];
        if (l == 0 && r == p.size) return mark(v, f);
        p.orient(l, r);
        if (!p.height) {
            update_block(v, l, r, p.dirty ? M::h(p.lazy, f) : f, p.dirty ? &p.lazy : nullptr);
            p.dirty = false;
            return;
        }
        int a = p.child[0], b = p.child[1], m = p.pivot;
        if (l < m && m < r) {
            auto old = p.dirty ? &p.lazy : nullptr;
            update_edge(a, m - l, true, f, old);
            update_edge(b, r - m, false, f, old);
            p.dirty = false;
        } else {
            if (p.dirty) distribute(v);
            if (r <= m) update(a, l, r, f);
            else update(b, l - m, r - m, f);
        }
        p.sum = M::f(tree[a].sum, tree[b].sum);
    }

    template<int delta, bool nearby = false>
    int descend(int& k, int* path, int& depth, const T* value) {
        int v = root;
        while (tree[v].height) {
            auto& p = tree[v];
            if (p.dirty) distribute(v);
            if (p.rev) k = p.size - k - (delta < 0);
            p.size += delta;
            if constexpr (delta > 0) p.sum = M::f(p.sum, *value);
            assert(depth < path_capacity);
            path[depth++] = v;
            if constexpr (nearby) {
                if (k < p.pivot) p.pivot += delta, v = p.child[0];
                else k -= p.pivot, v = p.child[1];
            } else {
                prefetch(p);
                int m = p.pivot, d = k >= m;
                p.pivot += delta * (1 - d);
                v = p.child[d];
                k -= d ? m : 0;
            }
        }
        return v;
    }

    void replace(int v, int u, const int* path, int depth) {
        while (depth) {
            int parent = path[--depth];
            auto& p = tree[parent];
            p.child[p.child[1] == v] = u;
            if (p.rev) propagate(parent);
            u = balance(parent);
            v = parent;
        }
        root = u;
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
        if (tree[v].height) {
            propagate(v);
            collect(tree[v].child[0], a);
            collect(tree[v].child[1], a);
        } else {
            unpack(v);
            auto it = block(v).begin();
            a.insert(a.end(), it, it + tree[v].size);
        }
    }

    void compact() {
        if ((data.size() - vacant.size()) * width <= 4ULL * size() + 8 * width) return;
        vector<T> a;
        a.reserve(size());
        collect(root, a);
        tree.clear();
        data.clear();
        spare.clear();
        vacant.clear();
        root = build(a, 0, a.size());
    }

    int first = 0, last = 0, previous = 0;

    bool crosses(int l, int r) const {
        return l < last && first < r && (first < l || r < last);
    }

    template<class F>
    void for_parts(int l, int r, F f) const {
        assert(first < last);
        f(first + (last - min(last, r)), last - (max(first, l) - first));
        if (l < first) f(l, first);
        if (last < r) f(last, r);
    }

public:
    PackedAVLSequence() = default;
    explicit PackedAVLSequence(const vector<T>& a) {
        assert(a.size() <= size_t(max_size));
        if (a.empty()) return;
        reserve(a.size());
        root = build(a, 0, a.size());
    }

    void reserve(int n) {
        assert(n >= 0);
        int cap = 2 * (n / width + 1);
        tree.reserve(2 * cap);
        data.reserve(cap);
    }

    int size() const { return root < 0 ? 0 : tree[root].size; }

    void insert(int k, const T& value) {
        assert(0 <= k && k <= size() && size() < max_size);
        if (k < first) ++first, ++last;
        else if (k < last) {
            k = first + (last - k);
            ++last;
        }
        if (root < 0) root = leaf();
        int path[path_capacity], depth = 0;
        bool nearby = previous - k < width && k - previous < width;
        previous = k;
        int v = nearby ? descend<1, true>(k, path, depth, &value) : descend<1>(k, path, depth, &value);
        if (tree[v].dirty) unpack(v);
        if (tree[v].rev) k = tree[v].size - k;
        auto a = block(v).begin();
        auto& p = tree[v];
        move_backward(a + k, a + p.size, a + p.size + 1);
        a[k] = value;
        if (++p.size <= width) {
            p.sum = M::f(p.sum, value);
            return;
        }
        unpack(v);
        int u = branch(v, cut(v, width / 2));
        replace(v, u, path, depth);
    }

    void erase(int k) {
        assert(0 <= k && k < size());
        if (k < first) --first, --last;
        else if (k < last) {
            k = first + (last - k - 1);
            --last;
            if (last - first <= 1) first = last = 0;
        }
        int path[path_capacity], depth = 0;
        bool nearby = previous - k < width && k - previous < width;
        previous = k;
        int v = nearby ? descend<-1, true>(k, path, depth, nullptr) : descend<-1>(k, path, depth, nullptr);
        auto& p = tree[v];
        if (p.size == 1) {
            release(v);
            int u = -1;
            if (depth) {
                int parent = path[--depth];
                u = tree[parent].child[tree[parent].child[0] == v];
                if (tree[parent].rev) tree[u].rev ^= true;
                release(parent);
                v = parent;
            }
            replace(v, u, path, depth);
        } else {
            if (p.rev) k = p.size - 1 - k;
            auto a = block(v).begin();
            std::move(a + k + 1, a + p.size, a + k);
            p.sum = product(v, 0, --p.size);
            if (p.dirty) p.sum = M::g(p.sum, p.lazy);
            while (depth) {
                auto& q = tree[path[--depth]];
                q.sum = M::f(tree[q.child[0]].sum, tree[q.child[1]].sum);
            }
        }
        compact();
    }

    void reverse(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        if (r - l <= 1) return;
        if (first == last && !tree[root].height) {
            reverse_range(root, l, r);
            return;
        }
        if (r - l == size()) {
            tree[root].rev ^= true;
            if (first != last) {
                int old = first;
                first = r - last;
                last = r - old;
            }
            return;
        }
        if (first != last) {
            if (first == l && last == r) {
                first = last = 0;
                return;
            }
            root = reverse_range(root, first, last);
            compact();
        }
        first = l;
        last = r;
    }

    void apply(int l, int r, const L& f) {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return;
        if (!crosses(l, r)) return update(root, l, r, f);
        for_parts(l, r, [&](int i, int j) { update(root, i, j, f); });
    }

    T fold(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return M::e();
        if (!crosses(l, r)) return query(root, l, r);
        T x = M::e();
        for_parts(l, r, [&](int i, int j) { x = M::f(x, query(root, i, j)); });
        return x;
    }

    vector<T> to_vector() {
        vector<T> a;
        a.reserve(size());
        if (root >= 0) collect(root, a);
        if (first != last) std::reverse(a.begin() + first, a.begin() + last);
        return a;
    }
};

#endif

/**
 * @brief 動的列（ブロック AVL 木）
 */
