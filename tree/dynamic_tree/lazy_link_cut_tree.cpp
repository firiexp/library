#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LAZY_LINK_CUT_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_LAZY_LINK_CUT_TREE_CPP

template <class M>
class LazyLinkCutTree {
public:
    using S = typename M::S;
    using F = typename M::F;

private:
    struct Node {
        int child[2] = {-1, -1};
        int parent = -1;
        bool reversed = false, pending = false;
        S value, forward, backward;
        F lazy = M::id();

        explicit Node(const S &x) : value(x), forward(x), backward(x) {}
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

    void apply_action(int x, const F &f) {
        if (x == -1) return;
        Node &n = nodes[x];
        n.value = M::mapping(f, n.value);
        n.forward = M::mapping(f, n.forward);
        n.backward = M::mapping(f, n.backward);
        n.lazy = M::composition(f, n.lazy);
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
            n.lazy = M::id();
            n.pending = false;
        }
    }

    void pull(int x) {
        Node &n = nodes[x];
        n.forward = n.backward = n.value;
        if (n.child[0] != -1) {
            const Node &left = nodes[n.child[0]];
            n.forward = M::op(left.forward, n.forward);
            n.backward = M::op(n.backward, left.backward);
        }
        if (n.child[1] != -1) {
            const Node &right = nodes[n.child[1]];
            n.forward = M::op(n.forward, right.forward);
            n.backward = M::op(right.backward, n.backward);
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

    int expose_path(int u, int v) {
        reroot(u);
        return expose(v);
    }

public:
    explicit LazyLinkCutTree(int n, const S &value = M::e()) : nodes(n, Node(value)) {}

    void evert(int v) {
        reroot(v);
    }

    bool link(int u, int v) {
        int root = reroot(u);
        int other = expose(v);
        if (root == other || nodes[root].parent != -1) return false;
        if (other != v) splay(v);
        nodes[root].parent = v;
        return true;
    }

    bool cut(int u, int v) {
        int root = expose_path(u, v);
        if (root != u && root != v) return false;
        int side = root == u;
        int child = side ? v : u;
        if (nodes[root].child[side] != child || nodes[child].child[side ^ 1] != -1) return false;
        nodes[root].child[side] = -1;
        nodes[child].parent = -1;
        pull(root);
        return true;
    }

    void set(int v, const S &value) {
        splay(v);
        nodes[v].value = value;
        pull(v);
    }

    S get(int v) {
        splay(v);
        return nodes[v].value;
    }

    S fold(int u, int v) {
        return nodes[expose_path(u, v)].forward;
    }

    void apply(int u, int v, const F &f) {
        apply_action(expose_path(u, v), f);
    }
};

#endif

/**
 * @brief 動的森のパス更新・集約(Lazy Link-Cut Tree)
 */
