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
        int parent = -1, sz = 0;
        bool reversed = false, pending = false;
        unsigned char visits = 0;
        L lazy = M::l();
        T value, forward, backward;

        explicit Node(const T &x) : value(x), forward(x), backward(x) {}
    };

    vector<Node> nodes;
    bool building = true;

    int leader(int x) {
        int &p = nodes[x].child[0];
        return p < 0 ? x : p = leader(p);
    }

    bool join(int u, int v) {
        int a = leader(u), b = leader(v);
        if (a == b) {
            nodes[a].parent = -2 - u;
            return false;
        }
        int root = nodes[b].parent == -1 ? -2 - b : nodes[b].parent;
        if (nodes[a].child[0] < nodes[b].child[0]) {
            swap(a, b);
            swap(u, v);
        }
        while (u >= 0) {
            int p = std::exchange(nodes[u].parent, v);
            v = u;
            u = p;
        }
        nodes[b].parent = root;
        nodes[b].child[0] += nodes[a].child[0];
        nodes[a].child[0] = b;
        return true;
    }

    int aux_parent(int x) const {
        int p = nodes[x].parent;
        if (p < 0 || (nodes[p].child[0] != x && nodes[p].child[1] != x)) return -1;
        return p;
    }

    void reverse_path(int x) {
        if (x < 0 || nodes[x].sz == 1) return;
        Node &n = nodes[x];
        swap(n.child[0], n.child[1]);
        swap(n.forward, n.backward);
        n.reversed = !n.reversed;
    }

    void apply_action(int x, const L &act) {
        if (x == -1) return;
        Node &n = nodes[x];
        n.value = M::g(n.value, act);
        if (n.sz == 1) {
            n.forward = n.backward = n.value;
            return;
        }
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
        int a = n.child[0], b = n.child[1];
        n.sz = 1 + (a < 0 ? 0 : nodes[a].sz) + (b < 0 ? 0 : nodes[b].sz);
        T f = a < 0 ? n.value : M::f(nodes[a].forward, n.value);
        T r = b < 0 ? n.value : M::f(nodes[b].backward, n.value);
        n.forward = b < 0 ? std::move(f) : M::f(f, nodes[b].forward);
        n.backward = a < 0 ? std::move(r) : M::f(r, nodes[a].backward);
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
            if (up < 0 || (nodes[up].child[0] != top && nodes[up].child[1] != top)) return;
            Node &n = nodes[up];
            n.child[n.child[1] == top] = x;
            p = up;
        }
    }

    int balance(int &v, int count) {
        if (!count) return -1;
        int right = balance(v, count / 2);
        int x = v;
        v = nodes[x].parent;
        int left = balance(v, count - count / 2 - 1);
        nodes[x].child[0] = left;
        nodes[x].child[1] = right;
        if (left >= 0) nodes[left].parent = x;
        if (right >= 0) nodes[right].parent = x;
        pull(x);
        return x;
    }

    void prepare(int x) {
        assert(0 <= x && x < (int)nodes.size());
        if (nodes[x].sz) return;
        building = false;
        int k = 0;
        for (int v = x; v >= 0 && !nodes[v].sz; v = nodes[v].parent) {
            nodes[v].sz = 1;
            nodes[v].child[0] = -1;
            ++k;
        }
        if (k > 16) {
            int root = balance(x, k);
            nodes[root].parent = x;
        }
    }

    int expose(int x) {
        prepare(x);
        int last = -1;
        for (int y = x; y >= 0; y = nodes[y].parent) {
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
        nodes[root].parent = -1;
        reverse_path(root);
        return root;
    }

    int path(int u, int v) {
        int first = reroot(u);
        int last = expose(v);
        return first == last || nodes[first].parent >= 0 ? last : -1;
    }

    int rooted(int v) {
        int top = expose(v);
        if (nodes[top].parent == -1) return top;
        reroot(-2 - nodes[top].parent);
        return expose(v);
    }

    inline static constexpr int limit = 32;

    int trace(int x, int *p) {
        if (++nodes[x].visits % limit == 0) return 0;
        int count = 0;
        while (x >= 0) {
            if (count == limit) return 0;
            p[count++] = x;
            x = nodes[x].parent;
        }
        return count;
    }

    template<bool update>
    T process(int u, int v, const L *act = nullptr) {
        prepare(u);
        prepare(v);
        int path_u[limit], path_v[limit];
        int a = trace(u, path_u), b = a ? trace(v, path_v) : 0;
        if (!b) {
            int top = path(u, v);
            assert(top != -1);
            if constexpr (update) apply_action(top, *act);
            return nodes[top].forward;
        }
        int height = a;
        assert(path_u[a - 1] == path_v[b - 1]);
        nodes[path_u[a - 1]].parent = -2 - u;
        do {
            push(path_u[--a]);
            --b;
        } while (a && b && path_u[a - 1] == path_v[b - 1]);
        Node &mid = nodes[path_u[a]];
        if constexpr (update) mid.value = M::g(mid.value, *act);
        T t = mid.value;
        for (int d : {0, 1}) {
            int k = d ? b : a;
            if (!k) continue;
            const int *p = d ? path_v : path_u;
            int side = mid.child[0] == p[k - 1];
            for (int i = k - 1; i >= 0; --i) {
                push(p[i]);
                Node &n = nodes[p[i]];
                int y = n.child[side], next = i ? p[i - 1] : -2;
                if (y == next) continue;
                if constexpr (update) {
                    apply_action(y, *act);
                    n.value = M::g(n.value, *act);
                } else {
                    if (y >= 0) {
                        const T &s = side != d ? nodes[y].forward : nodes[y].backward;
                        t = d ? M::f(t, s) : M::f(s, t);
                    }
                    t = d ? M::f(t, n.value) : M::f(n.value, t);
                }
                if (n.child[side ^ 1] != next) side = 0;
            }
            if constexpr (update) for (int i = 0; i < k; ++i) pull(p[i]);
        }
        if constexpr (update) for (int i = a; i < height; ++i) pull(path_u[i]);
        return t;
    }

public:
    explicit LazyLinkCutTree(int n, const T &value = M::e()) {
        assert(n >= 0);
        nodes.assign(n, Node(value));
    }

    explicit LazyLinkCutTree(const vector<T> &values) {
        assert(values.size() <= size_t(numeric_limits<int>::max()));
        nodes.reserve(values.size());
        for (const auto &v : values) nodes.emplace_back(v);
    }

    void evert(int v) {
        reroot(v);
    }

    int get_root(int v) {
        v = expose(v);
        if (nodes[v].parent < -1) return -2 - nodes[v].parent;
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
        int first = rooted(u);
        int last = expose(v);
        return first == last || nodes[first].parent >= 0 ? last : -1;
    }

    bool connected(int u, int v) {
        return lca(u, v) != -1;
    }

    int parent(int v) {
        if (rooted(v) != v) splay(v);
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
        if (building) return join(u, v);
        int root = reroot(u);
        int other = expose(v);
        if (root == other || nodes[root].parent >= 0) return false;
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
        if (!nodes[v].sz) {
            nodes[v].value = nodes[v].forward = nodes[v].backward = value;
            return;
        }
        splay(v);
        nodes[v].value = value;
        pull(v);
    }

    T get(int v) {
        assert(0 <= v && v < (int)nodes.size());
        if (nodes[v].sz) splay(v);
        return nodes[v].value;
    }

    T fold(int u, int v) {
        return process<false>(u, v);
    }

    void apply(int u, int v, const L &act) {
        process<true>(u, v, std::addressof(act));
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
