#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP

namespace link_cut_detail {
struct Links {
    int child[2] = {-1, -1}, p = -1, sz = 1;
    bool rev = false;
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
        return p == -1 || (nodes[p].child[0] != x && nodes[p].child[1] != x);
    }

    void reverse(int x) {
        if (x == -1) return;
        Node &nx = nodes[x];
        swap(nx.child[0], nx.child[1]);
        if constexpr (!is_void_v<M>) swap(nx.sum, nx.rsum);
        nx.rev ^= 1;
    }

    void push(int x) {
        if (x == -1 || !nodes[x].rev) return;
        reverse(nodes[x].child[0]);
        reverse(nodes[x].child[1]);
        nodes[x].rev = false;
    }

    void pull(int x) {
        Node &nx = nodes[x];
        if constexpr (is_void_v<M>) {
            int size = 1;
            for (int c : nx.child) if (c != -1) size += nodes[c].sz;
            nx.sz = size;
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
        pull(p);
    }

    bool replace(int top, int x, int up) {
        nodes[x].p = up;
        if (up == -1) return false;
        Node &a = nodes[up];
        if (a.child[0] == top) a.child[0] = x;
        else if (a.child[1] == top) a.child[1] = x;
        else return false;
        return true;
    }

public:
    void rotate(int x) {
        assert(!is_root(x));
        int p = nodes[x].p, up = nodes[p].p;
        push(p);
        push(x);
        rotate_up(x, p, nodes[p].child[1] == x);
        replace(p, x, up);
        pull(x);
    }

    void splay(int x) {
        if (is_root(x)) {
            push(x);
            return;
        }
        int p = nodes[x].p;
        while (true) {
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
        pull(x);
    }

private:
    int access(int x) {
        assert(0 <= x && x < n);
        int last = -1;
        for (int v = x; v != -1; v = nodes[v].p) {
            splay(v);
            if (nodes[v].child[1] != last) {
                nodes[v].child[1] = last;
                pull(v);
            }
            last = v;
        }
        return last;
    }

    int reroot(int u) {
        int top = access(u);
        reverse(top);
        return top;
    }

    int path(int u, int v) {
        int first = reroot(u);
        int last = access(v);
        return first == last || nodes[first].p != -1 ? last : -1;
    }

public:
    int expose(int x) {
        int top = access(x);
        if (top != x) splay(x);
        return top;
    }

    void evert(int x) { reroot(x); }

    int get_root(int x) {
        x = access(x);
        while (nodes[x].child[0] != -1) {
            push(x);
            x = nodes[x].child[0];
        }
        splay(x);
        return x;
    }

    bool connected(int u, int v) { return lca(u, v) != -1; }

    bool link(int u, int v) {
        int first = reroot(u);
        int last = access(v);
        if (first == last || nodes[first].p != -1) return false;
        if (last != v) splay(v);
        nodes[first].p = v;
        return true;
    }

    bool cut(int u, int v) {
        int top = path(u, v);
        if (top == -1 || nodes[top].sz != 2) return false;
        nodes[top].child[top == u] = -1;
        nodes[top == u ? v : u].p = -1;
        pull(top);
        return true;
    }

    int lca(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return u;
        int first = access(u);
        int last = access(v);
        return first == last || nodes[first].p != -1 ? last : -1;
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
        int top = path(u, v);
        assert(top != -1);
        return nodes[top].sum;
    }

    template <class F, class U = M, class = typename U::T>
    int find_first_false(int u, int v, F pred) {
        assert(pred(M::e()));
        int x = path(u, v);
        assert(x != -1);
        if (pred(nodes[x].sum)) return -1;
        T prefix = M::e();
        while (true) {
            push(x);
            int left = nodes[x].child[0];
            if (left != -1) {
                T next = M::f(prefix, nodes[left].sum);
                if (!pred(next)) {
                    x = left;
                    continue;
                }
                prefix = move(next);
            }
            prefix = M::f(prefix, nodes[x].val);
            if (!pred(prefix)) {
                splay(x);
                return x;
            }
            x = nodes[x].child[1];
        }
    }

    int dist(int u, int v) {
        int top = path(u, v);
        assert(top != -1);
        return nodes[top].sz - 1;
    }

    int jump(int u, int v, int k) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (k < 0) return -1;
        int x = path(u, v);
        if (x == -1 || k >= nodes[x].sz) return -1;
        if (k == 0) return u;
        if (k == nodes[x].sz - 1) return v;
        while (true) {
            push(x);
            int left = nodes[x].child[0] == -1 ? 0 : nodes[nodes[x].child[0]].sz;
            if (k == left) {
                splay(x);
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
