#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP

namespace link_cut_detail {
struct Links {
    int child[2] = {-1, -1}, p = -1;
    unsigned sz : numeric_limits<int>::digits;
    unsigned rev : 1;
    Links() : sz(1), rev(0) {}
};

template <class M>
struct Node : Links {
    using T = typename M::T;
    T val = M::e(), sum = M::e(), rsum = M::e();
};

template <>
struct Node<void> : Links {
    using T = void;
};
}

template <class M = void>
struct LinkCutTree {
    using Node = link_cut_detail::Node<M>;
    using T = typename Node::T;

    int n;
    vector<Node> nodes;

    explicit LinkCutTree(int n) : n(n) {
        assert(n >= 0);
        nodes.resize(n);
    }

    template <class U = M, class = enable_if_t<!is_void_v<U>>>
    explicit LinkCutTree(const vector<typename U::T> &values) : n(values.size()), nodes(n) {
        for (int i = 0; i < n; ++i) {
            nodes[i].val = nodes[i].sum = nodes[i].rsum = values[i];
        }
    }

    bool is_root(int x) const {
        assert(0 <= x && x < n);
        int p = nodes[x].p;
        return p < 0 || (nodes[p].child[0] != x && nodes[p].child[1] != x);
    }

private:
    void reverse_node(int x) {
        if (x == -1) return;
        Node &nx = nodes[x];
        swap(nx.child[0], nx.child[1]);
        if constexpr (!is_void_v<M>) swap(nx.sum, nx.rsum);
        nx.rev ^= 1;
    }

public:
    void reverse(int x) {
        index.clear();
        reverse_node(x);
    }

    void push(int x) {
        if (x == -1 || !nodes[x].rev) return;
        reverse_node(nodes[x].child[0]);
        reverse_node(nodes[x].child[1]);
        nodes[x].rev = false;
    }

    void pull(int x) {
        Node &nx = nodes[x];
        if constexpr (is_void_v<M>) {
            nx.sz = 1 + size_of(nx.child[0]) + size_of(nx.child[1]);
        } else {
            nx.sz = 1;
            nx.sum = nx.val;
            nx.rsum = nx.val;
            if (nx.child[0] != -1) {
                int y = nx.child[0];
                nx.sz += nodes[y].sz;
                nx.sum = M::f(nodes[y].sum, nx.sum);
                nx.rsum = M::f(nx.rsum, nodes[y].rsum);
            }
            if (nx.child[1] != -1) {
                int y = nx.child[1];
                nx.sz += nodes[y].sz;
                nx.sum = M::f(nx.sum, nodes[y].sum);
                nx.rsum = M::f(nodes[y].rsum, nx.rsum);
            }
        }
    }

private:
    void rotate_up(int x, int p, int d) {
        int middle = nodes[x].child[1 - d];
        nodes[p].child[d] = middle;
        if (middle != -1) nodes[middle].p = p;
        nodes[x].child[1 - d] = p;
        nodes[p].p = x;
        if constexpr (is_void_v<M>) {
            int sz = nodes[p].sz;
            nodes[p].sz = sz - nodes[x].sz + size_of(middle);
            nodes[x].sz = sz;
        } else pull(p);
    }

    bool replace(int top, int x, int up) {
        nodes[x].p = up;
        if (up < 0) return false;
        Node &a = nodes[up];
        if (a.child[0] == top) a.child[0] = x;
        else if (a.child[1] == top) a.child[1] = x;
        else return false;
        return true;
    }

public:
    void rotate(int x) {
        assert(!is_root(x));
        index.clear();
        int p = nodes[x].p, up = nodes[p].p;
        push(p);
        push(x);
        rotate_up(x, p, nodes[p].child[1] == x);
        replace(p, x, up);
        pull(x);
    }

private:
    int promote(int x) {
        index.clear();
        if (is_root(x)) {
            push(x);
            return 1;
        }
        int steps = 1;
        int p = nodes[x].p;
        while (true) {
            ++steps;
            bool single = is_root(p);
            int top = single ? p : nodes[p].p;
            int up = nodes[top].p;
            if (!single) push(top);
            push(p);
            push(x);
            int d = nodes[p].child[1] == x;
            if (!single) {
                int side = nodes[top].child[1] == p;
                if (side == d) rotate_up(p, top, side);
                else {
                    rotate_up(x, p, d);
                    p = top;
                    d = side;
                }
            }
            rotate_up(x, p, d);
            if (!replace(top, x, up)) break;
            p = up;
        }
        if constexpr (!is_void_v<M>) pull(x);
        return steps;
    }

public:
    void splay(int x) { promote(x); }

private:
    static constexpr int splay_depth = numeric_limits<unsigned>::digits;
    struct Position {
        int link, top, pos;
        int head(int x) const { return link < 0 ? x : link; }
        int above() const {
            assert(link < -1);
            return -2 - link;
        }
    };
    vector<Position> index;
    vector<int> vertex;
    long long work = 0;

    void build_index() {
        index.resize(n);
        vertex.clear();
        vertex.reserve(n);
        for (int t = 0; t < n; ++t) if (is_root(t)) {
            int x = t, p = nodes[t].p < 0 ? ~t : nodes[t].p;
            while (x >= 0 || !vertex.empty()) {
                while (x >= 0) {
                    push(x);
                    vertex.push_back(x);
                    x = nodes[x].child[0];
                }
                x = vertex.back();
                vertex.pop_back();
                index[x] = {p, 0, -1};
                p = x;
                x = nodes[x].child[1];
            }
        }
        auto &order = vertex;
        for (int i = 0; i < n; ++i) if (!index[i].top) {
            int l = order.size();
            for (int x = i; x >= 0 && !index[x].top; x = index[x].link) {
                order.push_back(x);
                index[x].top = 1;
            }
            std::reverse(order.begin() + l, order.end());
        }
        assert((int)order.size() == n);
        for (int i = n - 1; i >= 0; --i) {
            int x = order[i], p = index[x].link;
            if (p < 0) continue;
            index[p].top += index[x].top;
            int &heavy = index[p].pos;
            if (heavy < 0 || index[x].top > index[heavy].top) heavy = x;
        }
        int count = 0;
        for (int h : order) if (index[h].top > 0) {
            int p = index[h].link;
            int t = p < 0 ? p : index[p].top;
            assert(t < 0);
            for (int x = h; x >= 0;) {
                auto &v = index[x];
                int next = v.pos;
                v = {x == h ? -2 - max(-1, p) : h, t, count++};
                x = next;
            }
        }
        assert(count == n);
        for (int i = 0; i < n; ++i) vertex[index[i].pos] = i;
    }

    bool indexed() {
        if (!index.empty()) return true;
        if (work < 3LL * n) return false;
        work = 0;
        build_index();
        return true;
    }

    void defer_root(int top, int u) {
        assert(nodes[top].p < 0);
        nodes[top].p = -2 - u;
    }

    int pending_root(int top) const {
        assert(nodes[top].p < 0);
        return -2 - nodes[top].p;
    }

    int indexed_path(int u, int v, int k) {
        defer_root(~index[u].top, u);
        if (index[u].top != index[v].top) return -1;
        int x = u, y = v, a = 0, b = 0;
        int h = index[x].head(x), g = index[y].head(y);
        while (h != g) {
            if (index[x].pos > index[y].pos) {
                int length = index[x].pos - index[h].pos + 1;
                if (k >= 0 && k < length) return vertex[index[x].pos - k];
                if (k >= 0) k -= length;
                a += length;
                x = index[h].above();
                h = index[x].head(x);
            } else {
                b += index[y].pos - index[g].pos + 1;
                y = index[g].above();
                g = index[y].head(y);
            }
        }
        int diff = index[x].pos - index[y].pos;
        if (k < 0) return a + b + max(diff, -diff);
        if (k <= max(diff, 0)) return vertex[index[x].pos - k];
        k = b + max(diff, -diff) - k;
        if (k < 0) return -1;
        while (true) {
            int z = index[v].head(v);
            int length = index[v].pos - index[z].pos + 1;
            if (k < length) return vertex[index[v].pos - k];
            k -= length;
            v = index[z].above();
        }
    }

    int access(int x, int *branch = nullptr) {
        assert(0 <= x && x < n);
        int last = -1;
        for (int v = x; v >= 0; v = nodes[v].p) {
            int steps = promote(v);
            if (branch) {
                work += steps;
                if (nodes[v].p < 0) {
                    *branch = last;
                    return v;
                }
            }
            if (nodes[v].child[1] != last) {
                nodes[v].child[1] = last;
                pull(v);
            }
            last = v;
        }
        return last;
    }

    int reroot(int u) {
        work = 0;
        int top = access(u);
        nodes[top].p = -1;
        reverse_node(top);
        return top;
    }

    int reroot_path(int u, int v) {
        int first = reroot(u);
        int last = access(v);
        return first == last || nodes[first].p >= 0 ? last : -1;
    }

    int root_path(int x) {
        int top = access(x);
        int root = pending_root(top);
        if (root != -1) {
            reroot(root);
            top = access(x);
        }
        return top;
    }

    struct Path {
        int a, mid, b;
    };

    Path split(int u, int v, bool track = false) {
        int first = access(u);
        defer_root(first, u);
        int b = -1;
        int mid = access(v, &b);
        if (!track) work = 0;
        if (first != mid && nodes[first].p < 0) return {-1, -1, -1};
        return {nodes[mid].child[1], mid, b};
    }

    int size_of(int x) const { return x == -1 ? 0 : nodes[x].sz; }

public:
    int expose(int x) {
        int top = root_path(x);
        if (top != x) splay(x);
        return top;
    }

    void evert(int x) { reroot(x); }

    int get_root(int x) {
        assert(0 <= x && x < n);
        int top = index.empty() ? access(x) : ~index[x].top;
        int root = pending_root(top);
        if (root != -1) return root;
        x = top;
        while (nodes[x].child[0] != -1) {
            push(x);
            x = nodes[x].child[0];
        }
        splay(x);
        return x;
    }

    bool connected(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return true;
        if (!index.empty()) return index[u].top == index[v].top;
        int first = access(u);
        return first == access(v) || nodes[first].p >= 0;
    }

    bool link(int u, int v) {
        int first = reroot(u);
        int last = access(v);
        if (first == last || nodes[first].p >= 0) return false;
        if (last != v) splay(v);
        nodes[first].p = v;
        return true;
    }

    bool cut(int u, int v) {
        int top = reroot_path(u, v);
        if (top == -1 || nodes[top].sz != 2) return false;
        nodes[top].child[top == u] = -1;
        nodes[top == u ? v : u].p = -1;
        pull(top);
        return true;
    }

    int lca(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return u;
        int first = root_path(u);
        int last = access(v);
        return first == last || nodes[first].p >= 0 ? last : -1;
    }

    int parent(int x) {
        expose(x);
        if (nodes[x].child[0] == -1) return -1;
        x = nodes[x].child[0];
        push(x);
        while (nodes[x].child[1] != -1) {
            x = nodes[x].child[1];
            push(x);
        }
        splay(x);
        return x;
    }

    template <class U = M>
    void set(int x, const typename U::T &val) {
        assert(0 <= x && x < n);
        work = 0;
        splay(x);
        nodes[x].val = val;
        pull(x);
    }

    template <class U = M>
    typename U::T get(int x) const {
        assert(0 <= x && x < n);
        return nodes[x].val;
    }

    template <class U = M>
    typename U::T fold(int u, int v) {
        auto [a, mid, b] = split(u, v);
        assert(mid != -1);
        T result = nodes[mid].val;
        if (a != -1) result = M::f(nodes[a].rsum, result);
        if (b != -1) result = M::f(result, nodes[b].sum);
        return result;
    }

    template <class F, class U = M, class = typename U::T>
    int find_first_false(int u, int v, F pred) {
        assert(pred(M::e()));
        auto [a, mid, b] = split(u, v);
        assert(mid != -1);
        T prefix = M::e();
        int d = 0, x = b;
        if (a != -1 && !pred(nodes[a].rsum)) {
            d = 1;
            x = a;
        } else {
            prefix = a == -1 ? nodes[mid].val : M::f(nodes[a].rsum, nodes[mid].val);
            if (!pred(prefix)) return mid;
            if (b == -1 || pred(M::f(prefix, nodes[b].sum))) return -1;
        }
        int steps = 0;
        while (true) {
            ++steps;
            push(x);
            int left = nodes[x].child[d];
            if (left != -1) {
                T next = M::f(prefix, d ? nodes[left].rsum : nodes[left].sum);
                if (!pred(next)) {
                    x = left;
                    continue;
                }
                prefix = std::move(next);
            }
            prefix = M::f(prefix, nodes[x].val);
            if (!pred(prefix)) {
                if (steps > splay_depth) splay(x);
                return x;
            }
            x = nodes[x].child[d ^ 1];
        }
    }

    int dist(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (indexed()) {
            int d = indexed_path(u, v, -1);
            assert(d != -1);
            return d;
        }
        auto [a, mid, b] = split(u, v, true);
        assert(mid != -1);
        return size_of(a) + size_of(b);
    }

    int jump(int u, int v, int k) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (k < 0) return -1;
        if (indexed()) return indexed_path(u, v, k);
        auto [a, mid, b] = split(u, v, true);
        if (mid == -1) return -1;
        if (k == 0) return u;
        int up = size_of(a), length = up + size_of(b);
        if (k >= length) return k == length ? v : -1;
        if (k == up) return mid;
        int x = k < up ? a : b;
        k = k < up ? up - 1 - k : k - up - 1;
        int steps = 0;
        while (true) {
            ++steps;
            push(x);
            int left = size_of(nodes[x].child[0]);
            if (k == left) {
                work += steps;
                if (steps > splay_depth) splay(x);
                return x;
            }
            if (k < left) {
                x = nodes[x].child[0];
            } else {
                k -= left + 1;
                x = nodes[x].child[1];
            }
        }
    }
};

#endif

/**
 * @brief Link-Cut Tree
 */
