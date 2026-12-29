#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_IMPLICIT_TREAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_IMPLICIT_TREAP_CPP

template<class M, bool commutative = false>
struct ImplicitTreap {
    using T = typename M::T;
    using L = typename M::L;
private:
    static constexpr int width = commutative ? 32 : 12;
    struct Ordered { T rsum = M::e(); };
    struct Empty {};

public:
    struct Node : conditional_t<commutative, Empty, Ordered> {
        int ch[2], sz, lsz;
        unsigned pri;
        bool rev, dirty;
        T sum;
        L lazy;
        bool is_leaf() const { return ch[0] == -1; }
        explicit Node(unsigned p) : ch{-1, -1}, sz(0), lsz(0), pri(p), rev(false),
                                    dirty(false), sum(M::e()), lazy(M::l()) {}
    };
    vector<Node> nodes;
    vector<int> free_nodes;
    unsigned long long rng_state = 0x123456789abcdef0ull;
    int root = -1;

    ImplicitTreap() = default;

    explicit ImplicitTreap(const vector<T> &v) {
        assert(v.size() <= (~0u >> 1));
        int n = v.size();
        if (!n) return;
        reserve(n);
        int top = -1, last = -1;
        auto close = [&]() {
            int x = top;
            top = nodes[x].ch[1];
            last = link(nodes[x].ch[0], last, x);
        };
        int start = 0;
        for (int i = 1;; ++i) {
            unsigned p = i == n ? 0 : priority();
            if (p == ~0u) continue;
            last = leaf();
            blocks[last].assign(v.begin() + start, v.begin() + i);
            refresh(last);
            if (i == n) break;
            while (top != -1 && nodes[top].pri > p) close();
            int a = allocate(p);
            nodes[a].ch[0] = last;
            nodes[a].ch[1] = top;
            top = a;
            start = i;
        }
        while (top != -1) close();
        root = last;
    }

    void reserve(int n) {
        assert(n >= 0);
        int c = n / (width / 4) + 4;
        nodes.reserve(c);
        free_nodes.reserve(c);
        blocks.reserve(c);
    }

    int size() const { return root == -1 ? 0 : nodes[root].sz; }
    bool empty() const { return root == -1; }
    T all_fold() const { return empty() ? M::e() : nodes[root].sum; }

    void insert(int k, const T &x) {
        assert(0 <= k && k <= size() && unsigned(size()) < (~0u >> 1));
        unsigned pri = empty() ? ~0u : priority();
        if (empty()) root = leaf();
        if (!commutative || pri != ~0u) {
            root = insert_node(root, k, x, pri);
            return;
        }
        int v = root;
        while (true) {
            auto &p = nodes[v];
            if (p.is_leaf()) {
                if (p.rev || p.dirty) unpack(v);
                p.sum = M::f(p.sum, x);
                ++p.sz;
                auto &b = blocks[v];
                b.insert(b.begin() + k, x);
                return;
            }
            prefetch(p);
            if (p.rev || p.dirty) push(v);
            p.sum = M::f(p.sum, x);
            ++p.sz;
            int m = p.lsz;
            bool right = k > m;
            k -= right ? m : 0;
            p.lsz += !right;
            v = right ? p.ch[1] : p.ch[0];
        }
    }

    void push_front(const T &x) { insert(0, x); }
    void push_back(const T &x) { insert(size(), x); }

    T erase(int k) {
        assert(0 <= k && k < size());
        T x = M::e();
        root = erase_node(root, k, x);
        return x;
    }

    T pop_front() { return erase(0); }
    T pop_back() { return erase(size() - 1); }

    T get(int k) const {
        assert(0 <= k && k < size());
        return fold_node(root, k, k + 1);
    }

    vector<T> to_vector() const {
        vector<T> out;
        out.reserve(size());
        if (!empty()) collect(root, out, {});
        return out;
    }

    void set(int k, const T &x) {
        assert(0 <= k && k < size());
        set_node(root, k, x);
    }

    void apply(int l, int r, const L &x) {
        assert(0 <= l && l <= r && r <= size());
        if (l < r) apply_node(root, l, r, x);
    }

    void reverse(int l, int r) {
        assert(0 <= l && l <= r && r <= size());
        if (r - l > 1) reverse_node(root, l, r);
    }

    void move_range(int l, int r, int k) {
        assert(0 <= l && l <= r && r <= size());
        assert(0 <= k && k <= size() - (r - l));
        if (l == r || k == l) return;
        int a = min(k, l), b = k < l ? l : r, c = max(r, k + (r - l));
        rotate_node(root, a, b, c);
    }

    T fold(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return M::e();
        return fold_node(root, l, r);
    }

    pair<T, T> fold_both(int l, int r) const {
        auto x = fold(l, r);
        if constexpr (commutative) return {x, x};
        else return {x, l == r ? M::e() : fold_node(root, size() - r, size() - l, true)};
    }

    template<class F>
    int search_right(int l, F cond) const {
        assert(0 <= l && l <= size());
        T x = M::e();
        return l == size() ? l : search<false>(root, l, x, cond, {});
    }

    template<class F>
    int search_left(int r, F cond) const {
        assert(0 <= r && r <= size());
        T x = M::e();
        return r == 0 ? 0 : size() - search<true>(root, size() - r, x, cond, {});
    }

private:
    vector<vector<T>> blocks;

    int allocate(unsigned p) {
        int v;
        if (free_nodes.empty()) {
            assert(nodes.size() <= (~0u >> 1));
            v = nodes.size();
            nodes.emplace_back(p);
            blocks.emplace_back();
        } else {
            v = free_nodes.back();
            free_nodes.pop_back();
            auto &a = nodes[v];
            a.ch[0] = a.ch[1] = -1;
            a.sz = a.lsz = 0;
            a.pri = p;
            a.dirty = a.rev = false;
            a.sum = M::e();
        }
        return v;
    }

    int leaf() { return allocate(~0u); }

    int remaining = 0;
    unsigned rank = 0, phase = 0;
    unsigned random_word() {
        rng_state ^= rng_state << 7;
        rng_state ^= rng_state >> 9;
        return unsigned(rng_state);
    }
    unsigned priority() {
        constexpr int slack = 6;
        if (!remaining) remaining = width - slack + random_word() % (2 * slack + 1);
        if (--remaining) return ~0u;
        constexpr int bits = 10;
        if (!rank) phase = random_word() >> (32 - bits);
        unsigned p = ((rank ^ phase) << (29 - bits)) | (random_word() >> (3 + bits));
        unsigned bit = 1u << (bits - 1);
        while (rank & bit) {
            rank ^= bit;
            bit >>= 1;
        }
        rank ^= bit;
        return p;
    }

    void release(int v) {
        if (blocks[v].capacity() > 4 * width) vector<T>().swap(blocks[v]);
        else blocks[v].clear();
        free_nodes.push_back(v);
    }

    T product(int v, int l, int r, bool back = false) const {
        const auto &a = blocks[v];
        if constexpr (!commutative) {
            T x = back ? a[--r] : a[l++];
            while (l < r) x = M::f(x, back ? a[--r] : a[l++]);
            return x;
        }
        T x = a[l++];
        if (l == r) return x;
        T y = a[l++];
        for (; r - l >= 2; l += 2) {
            x = M::f(x, a[l]);
            y = M::f(y, a[l + 1]);
        }
        if (l < r) x = M::f(x, a[l]);
        return M::f(x, y);
    }

    void refresh(int v) {
        auto &p = nodes[v];
        if (blocks[v].capacity() > 4 * width && blocks[v].capacity() > 4 * blocks[v].size())
            vector<T>(blocks[v]).swap(blocks[v]);
        p.sz = blocks[v].size();
        p.sum = product(v, 0, p.sz);
        if constexpr (!commutative) {
            p.rsum = product(v, 0, p.sz, true);
            if (p.rev) swap(p.sum, p.rsum);
        }
    }

    void pull(int v) {
        auto &p = nodes[v];
        p.sum = M::f(nodes[p.ch[0]].sum, nodes[p.ch[1]].sum);
        if constexpr (!commutative) {
            p.rsum = M::f(nodes[p.ch[1]].rsum, nodes[p.ch[0]].rsum);
            if (p.rev) swap(p.sum, p.rsum);
        }
    }

    void toggle(int v) {
        auto &p = nodes[v];
        p.rev ^= true;
        if constexpr (!commutative) swap(p.sum, p.rsum);
    }

    void mark(int v, const L &x) {
        auto &a = nodes[v];
        a.sum = M::g(a.sum, x);
        if constexpr (!commutative) a.rsum = a.sz == 1 ? a.sum : M::g(a.rsum, x);
        a.lazy = a.dirty ? M::h(a.lazy, x) : x;
        a.dirty = true;
    }

    void unpack(int v) {
        auto &a = nodes[v];
        auto &b = blocks[v];
        if (a.rev) std::reverse(b.begin(), b.end());
        if (a.dirty) for (auto &&x : b) x = M::g(x, a.lazy);
        a.rev = a.dirty = false;
    }

    void push(int v) {
        auto &a = nodes[v];
        if (a.rev) {
            swap(a.ch[0], a.ch[1]);
            a.lsz = a.sz - a.lsz;
            toggle(a.ch[0]);
            toggle(a.ch[1]);
            a.rev = false;
        }
        if (a.dirty) spread(v);
    }

    int link(int l, int r, int v) {
        auto &a = nodes[v];
        a.ch[0] = l;
        a.ch[1] = r;
        return reconnect(v);
    }

    int reconnect(int v) {
        auto &a = nodes[v];
        a.lsz = nodes[a.ch[0]].sz;
        a.sz = a.lsz + nodes[a.ch[1]].sz;
        pull(v);
        return v;
    }

    int insert_node(int v, int k, const T &x, unsigned pri) {
        auto &a = nodes[v];
        if (a.is_leaf()) {
            unpack(v);
            auto &b = blocks[v];
            b.insert(b.begin() + k, x);
            if (a.sz == 0 || pri == ~0u) {
                refresh(v);
                return v;
            }
            int r = leaf(), m = max(1, k);
            auto &c = blocks[v];
            blocks[r].assign(c.begin() + m, c.end());
            c.erase(c.begin() + m, c.end());
            refresh(v);
            refresh(r);
            return link(v, r, allocate(pri));
        }
        push(v);
        bool left = k <= a.lsz;
        a.lsz += left;
        ++a.sz;
        if constexpr (commutative) a.sum = M::f(a.sum, x);
        int c = left ? insert_node(a.ch[0], k, x, pri) : insert_node(a.ch[1], k - a.lsz, x, pri);
        auto &p = nodes[v];
        if (nodes[c].pri < p.pri) {
            int u = nodes[c].ch[0], w = nodes[c].ch[1];
            if (left) return link(u, link(w, p.ch[1], v), c);
            return link(link(p.ch[0], u, v), w, c);
        }
        (left ? p.ch[0] : p.ch[1]) = c;
        if constexpr (!commutative) pull(v);
        return v;
    }

    int erase_gap(int a, int b, T &x) {
        if (nodes[a].pri < nodes[b].pri) {
            push(a);
            return link(nodes[a].ch[0], erase_gap(nodes[a].ch[1], b, x), a);
        }
        if (!nodes[b].is_leaf()) {
            push(b);
            return link(erase_gap(a, nodes[b].ch[0], x), nodes[b].ch[1], b);
        }
        unpack(a);
        unpack(b);
        auto &l = blocks[a], &r = blocks[b];
        x = std::move(r[0]);
        l.insert(l.end(), r.begin() + 1, r.end());
        refresh(a);
        release(b);
        return a;
    }

    int erase_node(int v, int k, T &x) {
        auto &a = nodes[v];
        if (a.is_leaf()) {
            if (a.rev) k = a.sz - 1 - k;
            auto &b = blocks[v];
            x = std::move(b[k]);
            if (a.dirty) x = M::g(x, a.lazy);
            b.erase(b.begin() + k);
            if (b.empty()) {
                release(v);
                return -1;
            }
            refresh(v);
            if (a.dirty) {
                a.sum = M::g(a.sum, a.lazy);
                if constexpr (!commutative) a.rsum = M::g(a.rsum, a.lazy);
            }
            return v;
        }
        prefetch(a);
        if (a.rev || a.dirty) push(v);
        if (k == a.lsz) {
            int u = erase_gap(a.ch[0], a.ch[1], x);
            release(v);
            return u;
        }
        if (k < a.lsz) {
            a.ch[0] = erase_node(a.ch[0], k, x);
            if (a.ch[0] == -1) {
                release(v);
                return a.ch[1];
            }
            --a.lsz;
        } else a.ch[1] = erase_node(a.ch[1], k - a.lsz, x);
        --a.sz;
        pull(v);
        return v;
    }

    void set_node(int v, int k, const T &x) {
        auto &a = nodes[v];
        if (a.is_leaf()) {
            unpack(v);
            blocks[v][k] = x;
            refresh(v);
            return;
        }
        push(v);
        if (k < a.lsz) set_node(a.ch[0], k, x);
        else set_node(a.ch[1], k - a.lsz, x);
        pull(v);
    }

    static const T &total(const Node &p, bool back) {
        if constexpr (!commutative) if (back) return p.rsum;
        return p.sum;
    }

    T fold_end(int v, int k, bool back) const {
        const auto &p = nodes[v];
        if (k == p.sz) return p.sum;
        if (!p.is_leaf()) prefetch(p);
        back ^= p.rev;
        int m = back ? p.sz - p.lsz : p.lsz;
        int a = back ? p.ch[1] : p.ch[0], b = back ? p.ch[0] : p.ch[1];
        T y = p.is_leaf() ? (back ? product(v, p.sz - k, p.sz) : product(v, 0, k)) :
              k <= m ? fold_end(a, k, back) : M::f(nodes[a].sum, fold_end(b, k - m, back));
        return p.dirty ? M::g(y, p.lazy) : y;
    }

    T fold_node(int v, int l, int r, bool back = false) const {
        while (!back && !nodes[v].rev && !nodes[v].dirty && !nodes[v].is_leaf()) {
            const auto &a = nodes[v];
            if (r <= a.lsz) v = a.ch[0];
            else if (l >= a.lsz) {
                l -= a.lsz;
                r -= a.lsz;
                v = a.ch[1];
            } else break;
        }
        const auto &p = nodes[v];
        if (!l && r == p.sz) return total(p, back);
        back ^= p.rev;
        int m = back ? p.sz - p.lsz : p.lsz;
        int a = back ? p.ch[1] : p.ch[0], b = back ? p.ch[0] : p.ch[1];
        auto part = [&]() {
            if (p.is_leaf()) return back ? product(v, p.sz - r, p.sz - l, true) : product(v, l, r);
            if (r <= m) return fold_node(a, l, r, back);
            if (l >= m) return fold_node(b, l - m, r - m, back);
            if constexpr (commutative) return M::f(fold_end(a, m - l, !back), fold_end(b, r - m, back));
            else return M::f(fold_node(a, l, m, back), fold_node(b, 0, r - m, back));
        };
        T x = part();
        return p.dirty ? M::g(x, p.lazy) : x;
    }

    void update_block(int v, int l, int r, const L &x, bool dirty, const L &old) {
        auto update = [&](int i, int j, const L &z) {
            auto &b = blocks[v];
            for (; i < j; ++i) b[i] = M::g(b[i], z);
        };
        if (dirty) {
            update(0, l, old);
            update(l, r, x);
            update(r, nodes[v].sz, old);
        } else update(l, r, x);
        refresh(v);
    }

    void apply_end(int v, int k, bool back, L x, bool dirty, L old) {
        auto &p = nodes[v];
        if (k == p.sz) return mark(v, x);
        if (!p.is_leaf()) prefetch(p);
        if (p.dirty) {
            x = M::h(p.lazy, x);
            old = dirty ? M::h(p.lazy, old) : p.lazy;
            dirty = true;
            p.dirty = false;
        }
        back ^= p.rev;
        if (p.is_leaf()) {
            int i = back ? p.sz - k : 0;
            return update_block(v, i, i + k, x, dirty, old);
        }
        int m = back ? p.sz - p.lsz : p.lsz;
        int a = back ? p.ch[1] : p.ch[0], b = back ? p.ch[0] : p.ch[1];
        if (k <= m) {
            if (dirty) mark(b, old);
            apply_end(a, k, back, x, dirty, old);
        } else {
            mark(a, x);
            apply_end(b, k - m, back, x, dirty, old);
        }
        pull(v);
    }

    void apply_node(int v, int l, int r, const L &x) {
        auto &a = nodes[v];
        if (l == 0 && r == a.sz) return mark(v, x);
        if (a.rev) {
            swap(l, r);
            l = a.sz - l;
            r = a.sz - r;
        }
        if (a.is_leaf()) {
            update_block(v, l, r, a.dirty ? M::h(a.lazy, x) : x, a.dirty, a.lazy);
            a.dirty = false;
            return;
        }
        int m = a.lsz;
        if (l < m && m < r) {
            L next = a.dirty ? M::h(a.lazy, x) : x;
            apply_end(a.ch[0], m - l, true, next, a.dirty, a.lazy);
            apply_end(a.ch[1], r - m, false, next, a.dirty, a.lazy);
        } else {
            if (a.dirty) spread(v);
            if (r <= m) apply_node(a.ch[0], l, r, x);
            else apply_node(a.ch[1], l - m, r - m, x);
        }
        a.dirty = false;
        pull(v);
    }

    struct Tags {
        bool rev = false, dirty = false;
        L lazy = M::l();

        void append(const Node &p) {
            rev ^= p.rev;
            if (p.dirty) {
                lazy = dirty ? M::h(p.lazy, lazy) : p.lazy;
                dirty = true;
            }
        }

        T apply(const T &x) const { return dirty ? M::g(x, lazy) : x; }
    };

    void collect(int v, vector<T> &out, Tags tag) const {
        const auto &p = nodes[v];
        tag.append(p);
        if (p.is_leaf()) {
            const auto &b = blocks[v];
            if (!tag.dirty && !tag.rev) out.insert(out.end(), b.begin(), b.end());
            else for (int i = 0; i < p.sz; ++i) out.push_back(tag.apply(b[tag.rev ? p.sz - i - 1 : i]));
            return;
        }
        collect(tag.rev ? p.ch[1] : p.ch[0], out, tag);
        collect(tag.rev ? p.ch[0] : p.ch[1], out, tag);
    }

    template<bool Back, class F>
    int search(int v, int k, T &x, F &cond, Tags tag) const {
        const auto &p = nodes[v];
        auto try_add = [&](const T &a) {
            T b = tag.apply(a);
            T y = Back ? M::f(b, x) : M::f(x, b);
            if (!cond(y)) return false;
            x = std::move(y);
            return true;
        };
        if (!k && try_add(total(p, tag.rev))) return p.sz;
        tag.append(p);
        bool d = tag.rev ^ Back;
        if (p.is_leaf()) {
            for (; k < p.sz; ++k) if (!try_add(blocks[v][d ? p.sz - k - 1 : k])) break;
            return k;
        }
        int m = d ? p.sz - p.lsz : p.lsz;
        if (k < m) {
            int i = search<Back>(d ? p.ch[1] : p.ch[0], k, x, cond, tag);
            if (i < m) return i;
        }
        return m + search<Back>(d ? p.ch[0] : p.ch[1], max(0, k - m), x, cond, tag);
    }

    using Step = unsigned long long;
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    void spread(int v) {
        auto &a = nodes[v];
        mark(a.ch[0], a.lazy);
        mark(a.ch[1], a.lazy);
        a.dirty = false;
    }

    vector<Step> trace[2];

    void prefetch([[maybe_unused]] const Node &a) const {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_prefetch(&nodes[a.ch[0]]);
        __builtin_prefetch(&nodes[a.ch[1]]);
#endif
    }

    int advance(int v, int &i, int &rev, vector<Step> &path, int &size, unsigned side) {
        auto &u = nodes[v];
        prefetch(u);
        if (u.dirty) spread(v);
        rev ^= u.rev;
        u.rev = rev;
        int m = u.lsz + ((u.sz - u.lsz) - u.lsz) * rev;
        int d = i >= m;
        i -= d ? m : 0;
        unsigned out = side ^ d ^ 1;
        d ^= rev;
        Step w = (Step(u.pri + 1) << 33) | (Step(v) << 2) | (d << 1) | out;
        ++size;
        if (size_t(size) == path.size()) path.resize(size_t(size) * 2);
        path[size] = w;
        return u.ch[d];
    }

    pair<int, int> exchange(int a, int i, int b, int j) {
        assert(0 <= i && i < nodes[a].sz && 0 <= j && j < nodes[b].sz);
        if (trace[0].empty()) for (auto &path : trace) path.resize(64);
        int h[2]{}, ra = 0, rb = 0;
        while (!nodes[a].is_leaf() && !nodes[b].is_leaf()) {
            a = advance(a, i, ra, trace[0], h[0], 0);
            b = advance(b, j, rb, trace[1], h[1], 1);
        }
        while (!nodes[a].is_leaf()) a = advance(a, i, ra, trace[0], h[0], 0);
        while (!nodes[b].is_leaf()) b = advance(b, j, rb, trace[1], h[1], 1);
        if (ra) toggle(a);
        if (rb) toggle(b);
        if (!i && !j) {
            swap(a, b);
        } else {
            unpack(a);
            unpack(b);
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
            refresh(a);
            refresh(b);
        }
        const Step *x = trace[0].data() + h[0], *y = trace[1].data() + h[1];
        int cur[2] = {a, b};
        while (*x | *y) {
            bool take = *x >= *y;
            Step s = max(*x, *y);
            x -= take;
            y -= !take;
            int v = unsigned(s >> 2) & (~0u >> 1);
            int d = s >> 1 & 1;
            int &t = cur[s & 1];
            auto &p = nodes[v];
            if constexpr (commutative) nodes[t].rev ^= p.rev;
            else if (p.rev) toggle(t);
            p.ch[d] = t;
            reconnect(v);
            t = v;
        }
        return {cur[0], cur[1]};
    }

    void rotate_node(int v, int l, int m, int r) {
        auto &a = nodes[v];
        if (a.is_leaf()) {
            if constexpr (!commutative) unpack(v);
            auto &b = blocks[v];
            if (a.rev) std::rotate(b.end() - r, b.end() - m, b.end() - l);
            else std::rotate(b.begin() + l, b.begin() + m, b.begin() + r);
            if constexpr (!commutative) refresh(v);
            return;
        }
        push(v);
        int p = a.lsz;
        if (r <= p) rotate_node(a.ch[0], l, m, r);
        else if (p <= l) rotate_node(a.ch[1], l - p, m - p, r - p);
        else if (m == p) {
            reverse_node(v, l, m);
            reverse_node(v, m, r);
            reverse_node(v, l, r);
        } else {
            bool mirror = p > m;
            if (mirror) {
                toggle(a.ch[0]);
                toggle(a.ch[1]);
                swap(a.ch[0], a.ch[1]);
                swap(l, r);
                l = a.sz - l;
                m = a.sz - m;
                r = a.sz - r;
                p = a.sz - p;
            }
            auto [x, y] = exchange(a.ch[0], l, a.ch[1], m - p);
            toggle(x);
            toggle(y);
            auto [u, w] = exchange(x, a.sz - r, y, p - l);
            if (!mirror) {
                toggle(u);
                toggle(w);
                swap(u, w);
            }
            a.ch[0] = u;
            a.ch[1] = w;
            a.lsz = nodes[u].sz;
        }
        if constexpr (!commutative) pull(v);
    }

    void reverse_node(int v, int l, int r) {
        auto &a = nodes[v];
        if (!l && r == a.sz) {
            toggle(v);
            return;
        }
        if (a.is_leaf()) {
            if constexpr (!commutative) unpack(v);
            auto &x = blocks[v];
            if (a.rev) std::reverse(x.end() - r, x.end() - l);
            else std::reverse(x.begin() + l, x.begin() + r);
            if constexpr (!commutative) refresh(v);
            return;
        }
        push(v);
        int x = a.ch[0], y = a.ch[1], m = a.lsz, n = a.sz;
        if (r <= m) reverse_node(x, l, r);
        else if (m <= l) reverse_node(y, l - m, r - m);
        else {
            toggle(y);
            auto z = exchange(x, l, y, n - r);
            a.ch[0] = z.first;
            a.ch[1] = z.second;
            a.lsz = nodes[a.ch[0]].sz;
            toggle(a.ch[1]);
        }
        if constexpr (!commutative) pull(v);
    }
};

#endif

/**
 * @brief Implicit Treap
 */
