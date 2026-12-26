#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LAZY_LINK_CUT_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LAZY_LINK_CUT_TREE_CPP

template <class M>
class LazyLinkCutTree {
public:
    using T = typename M::T;
    using L = typename M::L;

private:
    struct Node {
        int child[2] = {-1, -1};
        int parent = -1, sz = 1;
        bool reversed = false, pending = false;
        T value, forward, backward;
        L lazy = M::l();

        explicit Node(const T &x) : value(x), forward(x), backward(x) {}
    };

    vector<Node> nodes;

    int aux_parent(int x) const {
        int p = nodes[x].parent;
        if (p == -1 || (nodes[p].child[0] != x && nodes[p].child[1] != x)) return -1;
        return p;
    }

    void reverse_path(int x) {
        if (x == -1) return;
        Node &n = nodes[x];
        swap(n.child[0], n.child[1]);
        swap(n.forward, n.backward);
        n.reversed = !n.reversed;
    }

    void apply_action(int x, const L &act) {
        if (x == -1) return;
        Node &n = nodes[x];
        n.value = M::g(n.value, act);
        n.forward = M::g(n.forward, act);
        n.backward = M::g(n.backward, act);
        n.lazy = n.pending ? M::h(n.lazy, act) : act;
        n.pending = true;
    }

    void push(int x) {
        Node &n = nodes[x];
        if (n.reversed) {
            reverse_path(n.child[0]);
            reverse_path(n.child[1]);
            n.reversed = false;
        }
        if (n.pending) {
            apply_action(n.child[0], n.lazy);
            apply_action(n.child[1], n.lazy);
            n.lazy = M::l();
            n.pending = false;
        }
    }

    void pull(int x) {
        Node &n = nodes[x];
        n.sz = 1;
        n.forward = n.backward = n.value;
        if (n.child[0] != -1) {
            const Node &left = nodes[n.child[0]];
            n.sz += left.sz;
            n.forward = M::f(left.forward, n.forward);
            n.backward = M::f(n.backward, left.backward);
        }
        if (n.child[1] != -1) {
            const Node &right = nodes[n.child[1]];
            n.sz += right.sz;
            n.forward = M::f(n.forward, right.forward);
            n.backward = M::f(right.backward, n.backward);
        }
    }

    void rotate(int x, int p, int dir) {
        int middle = nodes[x].child[dir ^ 1];
        nodes[p].child[dir] = middle;
        if (middle != -1) nodes[middle].parent = p;
        nodes[x].child[dir ^ 1] = p;
        nodes[p].parent = x;
        pull(p);
    }

    void splay(int x) {
        int p = aux_parent(x);
        if (p == -1) {
            push(x);
            return;
        }
        while (true) {
            int g = aux_parent(p);
            int top = g == -1 ? p : g;
            int up = nodes[top].parent;
            if (g != -1) push(g);
            push(p);
            push(x);
            nodes[x].sz = nodes[top].sz;
            nodes[x].forward = nodes[top].forward;
            nodes[x].backward = nodes[top].backward;
            int dir = nodes[p].child[1] == x;
            if (g != -1) {
                int side = nodes[top].child[1] == p;
                if (side == dir) rotate(p, top, side);
                else {
                    rotate(x, p, dir);
                    p = top;
                    dir = side;
                }
            }
            rotate(x, p, dir);
            nodes[x].parent = up;
            if (up == -1) return;
            Node &n = nodes[up];
            if (n.child[0] == top) n.child[0] = x;
            else if (n.child[1] == top) n.child[1] = x;
            else return;
            p = up;
        }
    }

    int expose(int x) {
        assert(0 <= x && x < (int)nodes.size());
        int last = -1;
        for (int y = x; y != -1; y = nodes[y].parent) {
            splay(y);
            if (nodes[y].child[1] != last) {
                nodes[y].child[1] = last;
                pull(y);
            }
            last = y;
        }
        return last;
    }

    int reroot(int v) {
        int root = expose(v);
        reverse_path(root);
        return root;
    }

    int path(int u, int v) {
        assert(0 <= u && u < (int)nodes.size() && 0 <= v && v < (int)nodes.size());
        int first = reroot(u);
        int last = expose(v);
        return first == last || nodes[first].parent != -1 ? last : -1;
    }

public:
    explicit LazyLinkCutTree(int n, const T &value = M::e()) : nodes(n, Node(value)) {
        assert(n >= 0);
    }

    explicit LazyLinkCutTree(const vector<T> &values) {
        nodes.reserve(values.size());
        for (const auto &v : values) nodes.emplace_back(v);
    }

    void evert(int v) {
        reroot(v);
    }

    int get_root(int v) {
        v = expose(v);
        while (nodes[v].child[0] != -1) {
            push(v);
            v = nodes[v].child[0];
        }
        splay(v);
        return v;
    }

    int lca(int u, int v) {
        assert(0 <= u && u < (int)nodes.size() && 0 <= v && v < (int)nodes.size());
        if (u == v) return u;
        int first = expose(u);
        int last = expose(v);
        return first == last || nodes[first].parent != -1 ? last : -1;
    }

    bool connected(int u, int v) {
        return lca(u, v) != -1;
    }

    int parent(int v) {
        int top = expose(v);
        if (top != v) splay(v);
        if (nodes[v].child[0] == -1) return -1;
        v = nodes[v].child[0];
        push(v);
        while (nodes[v].child[1] != -1) {
            v = nodes[v].child[1];
            push(v);
        }
        splay(v);
        return v;
    }

    bool link(int u, int v) {
        assert(0 <= u && u < (int)nodes.size() && 0 <= v && v < (int)nodes.size());
        int root = reroot(u);
        int other = expose(v);
        if (root == other || nodes[root].parent != -1) return false;
        if (other != v) splay(v);
        nodes[root].parent = v;
        return true;
    }

    bool cut(int u, int v) {
        int root = path(u, v);
        if (root == -1 || nodes[root].sz != 2) return false;
        int side = root == u;
        int child = side ? v : u;
        nodes[root].child[side] = -1;
        nodes[child].parent = -1;
        pull(root);
        return true;
    }

    void set(int v, const T &value) {
        assert(0 <= v && v < (int)nodes.size());
        splay(v);
        nodes[v].value = value;
        pull(v);
    }

    T get(int v) {
        assert(0 <= v && v < (int)nodes.size());
        splay(v);
        return nodes[v].value;
    }

    T fold(int u, int v) {
        int root = path(u, v);
        assert(root != -1);
        return nodes[root].forward;
    }

    void apply(int u, int v, const L &act) {
        int root = path(u, v);
        assert(root != -1);
        apply_action(root, act);
    }

    int dist(int u, int v) {
        int root = path(u, v);
        assert(root != -1);
        return nodes[root].sz - 1;
    }

    int jump(int u, int v, int k) {
        assert(0 <= u && u < (int)nodes.size() && 0 <= v && v < (int)nodes.size());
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
 * @brief 動的森のパス更新・集約(Lazy Link-Cut Tree)
 */
