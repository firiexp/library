#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LINK_CUT_TREE_CPP

template <class M>
struct LinkCutTree {
    using T = typename M::T;

    struct Node {
        int l, r, p, sz;
        bool rev;
        T val, sum, rsum;
        Node() : l(-1), r(-1), p(-1), sz(1), rev(false), val(M::e()), sum(M::e()), rsum(M::e()) {}
    };

    int n;
    vector<Node> nodes;
    vector<int> push_stack;

    explicit LinkCutTree(int n) : n(n), nodes(n), push_stack() {
        push_stack.reserve(64);
    }

    bool is_root(int x) const {
        int p = nodes[x].p;
        return p == -1 || (nodes[p].l != x && nodes[p].r != x);
    }

    void reverse(int x) {
        if (x == -1) return;
        Node &nx = nodes[x];
        swap(nx.l, nx.r);
        swap(nx.sum, nx.rsum);
        nx.rev ^= 1;
    }

    void push(int x) {
        if (x == -1 || !nodes[x].rev) return;
        reverse(nodes[x].l);
        reverse(nodes[x].r);
        nodes[x].rev = false;
    }

    void pull(int x) {
        Node &nx = nodes[x];
        nx.sz = 1;
        nx.sum = nx.val;
        nx.rsum = nx.val;
        if (nx.l != -1) {
            int y = nx.l;
            nx.sz += nodes[y].sz;
            nx.sum = M::f(nodes[y].sum, nx.sum);
            nx.rsum = M::f(nx.rsum, nodes[y].rsum);
        }
        if (nx.r != -1) {
            int y = nx.r;
            nx.sz += nodes[y].sz;
            nx.sum = M::f(nx.sum, nodes[y].sum);
            nx.rsum = M::f(nodes[y].rsum, nx.rsum);
        }
    }

private:
    void rotate_links(int x) {
        Node &nx = nodes[x];
        int p = nx.p;
        Node &np = nodes[p];
        int g = np.p;
        if (np.l == x) {
            int b = nx.r;
            nx.r = p;
            np.l = b;
            if (b != -1) nodes[b].p = p;
        } else {
            int b = nx.l;
            nx.l = p;
            np.r = b;
            if (b != -1) nodes[b].p = p;
        }
        np.p = x;
        nx.p = g;
        if (g != -1) {
            Node &ng = nodes[g];
            if (ng.l == p) {
                ng.l = x;
            } else if (ng.r == p) {
                ng.r = x;
            }
        }
        pull(p);
    }

public:
    void rotate(int x) {
        rotate_links(x);
        pull(x);
    }

    void splay(int x) {
        if (is_root(x)) {
            push(x);
            return;
        }
        push_stack.clear();
        push_stack.emplace_back(x);
        for (int y = x; !is_root(y); y = nodes[y].p) push_stack.emplace_back(nodes[y].p);
        for (int i = (int)push_stack.size() - 1; i >= 0; --i) {
            push(push_stack[i]);
        }
        while (!is_root(x)) {
            int p = nodes[x].p;
            int g = nodes[p].p;
            if (!is_root(p)) {
                bool zigzig = (nodes[p].l == x) == (nodes[g].l == p);
                rotate_links(zigzig ? p : x);
            }
            rotate_links(x);
        }
        pull(x);
    }

    int expose(int x) {
        int rp = -1;
        for (int cur = x; cur != -1; cur = nodes[cur].p) {
            splay(cur);
            if (nodes[cur].r != rp) {
                nodes[cur].r = rp;
                pull(cur);
            }
            rp = cur;
        }
        splay(x);
        return rp;
    }

    void evert(int x) {
        expose(x);
        reverse(x);
    }

    int get_root(int x) {
        expose(x);
        while (nodes[x].l != -1) {
            push(x);
            x = nodes[x].l;
        }
        splay(x);
        return x;
    }

    bool connected(int u, int v) {
        if (u == v) return true;
        expose(u);
        expose(v);
        return nodes[u].p != -1;
    }

    bool link(int u, int v) {
        evert(u);
        expose(v);
        if (u == v || nodes[u].p != -1) return false;
        nodes[u].p = v;
        nodes[v].r = u;
        pull(v);
        return true;
    }

    bool cut(int u, int v) {
        evert(u);
        expose(v);
        if (nodes[v].l != u || nodes[u].r != -1) return false;
        nodes[v].l = -1;
        nodes[u].p = -1;
        pull(v);
        return true;
    }

    int lca(int u, int v) {
        if (u == v) return u;
        expose(u);
        int ancestor = expose(v);
        return nodes[u].p == -1 ? -1 : ancestor;
    }

    int parent(int x) {
        expose(x);
        if (nodes[x].l == -1) return -1;
        x = nodes[x].l;
        push(x);
        while (nodes[x].r != -1) {
            x = nodes[x].r;
            push(x);
        }
        splay(x);
        return x;
    }

    void set(int x, const T &val) {
        splay(x);
        nodes[x].val = val;
        pull(x);
    }

    T get(int x) const {
        return nodes[x].val;
    }

    T fold(int u, int v) {
        evert(u);
        expose(v);
        return nodes[v].sum;
    }

    template<class F>
    int find_first_false(int u, int v, F pred) {
        assert(pred(M::e()));
        evert(u);
        expose(v);
        if (pred(nodes[v].sum)) return -1;
        T prefix = M::e();
        int x = v;
        while (true) {
            push(x);
            int left = nodes[x].l;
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
            x = nodes[x].r;
        }
    }

    int dist(int u, int v) {
        evert(u);
        expose(v);
        return nodes[v].sz - 1;
    }

    int jump(int u, int v, int k) {
        if (k < 0) return -1;
        evert(u);
        expose(v);
        if ((u != v && nodes[u].p == -1) || k >= nodes[v].sz) return -1;
        int x = v;
        while (true) {
            push(x);
            int left = nodes[x].l == -1 ? 0 : nodes[nodes[x].l].sz;
            if (k == left) {
                splay(x);
                return x;
            }
            if (k < left) {
                x = nodes[x].l;
            } else {
                k -= left + 1;
                x = nodes[x].r;
            }
        }
    }
};

#endif

/**
 * @brief Link-Cut Tree
 */
