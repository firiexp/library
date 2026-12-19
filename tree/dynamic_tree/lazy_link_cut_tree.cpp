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
    vector<int> ancestors;

    bool is_root(int x) const {
        int p = nodes[x].parent;
        return p == -1 || (nodes[p].child[0] != x && nodes[p].child[1] != x);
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

    void rotate(int x) {
        int p = nodes[x].parent, g = nodes[p].parent;
        int dir = nodes[p].child[1] == x;
        int middle = nodes[x].child[dir ^ 1];
        if (!is_root(p)) nodes[g].child[nodes[g].child[1] == p] = x;
        nodes[x].parent = g;
        nodes[p].child[dir] = middle;
        if (middle != -1) nodes[middle].parent = p;
        nodes[x].child[dir ^ 1] = p;
        nodes[p].parent = x;
        pull(p);
        pull(x);
    }

    void splay(int x) {
        ancestors.clear();
        int y = x;
        ancestors.push_back(y);
        while (!is_root(y)) {
            y = nodes[y].parent;
            ancestors.push_back(y);
        }
        for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it) push(*it);
        while (!is_root(x)) {
            int p = nodes[x].parent;
            if (!is_root(p)) {
                int g = nodes[p].parent;
                bool aligned = (nodes[p].child[1] == x) == (nodes[g].child[1] == p);
                rotate(aligned ? p : x);
            }
            rotate(x);
        }
    }

    void expose(int x) {
        int last = -1;
        for (int y = x; y != -1; y = nodes[y].parent) {
            splay(y);
            nodes[y].child[1] = last;
            pull(y);
            last = y;
        }
        splay(x);
    }

    void expose_path(int u, int v) {
        evert(u);
        expose(v);
    }

public:
    explicit LazyLinkCutTree(int n, const S &value = M::e()) : nodes(n, Node(value)) {}

    void evert(int v) {
        expose(v);
        reverse_path(v);
    }

    bool link(int u, int v) {
        expose_path(u, v);
        if (u == v || nodes[u].parent != -1) return false;
        nodes[u].parent = v;
        return true;
    }

    bool cut(int u, int v) {
        expose_path(u, v);
        if (nodes[v].child[0] != u || nodes[u].child[1] != -1) return false;
        nodes[v].child[0] = -1;
        nodes[u].parent = -1;
        pull(v);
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
        expose_path(u, v);
        return nodes[v].forward;
    }

    void apply(int u, int v, const F &f) {
        expose_path(u, v);
        apply_action(v, f);
    }
};

#endif

/**
 * @brief 動的森のパス更新・集約(Lazy Link-Cut Tree)
 */
