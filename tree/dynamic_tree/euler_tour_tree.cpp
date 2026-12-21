#ifndef FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_EULER_TOUR_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_DYNAMIC_TREE_EULER_TOUR_TREE_CPP

#include "../../datastructure/container/hash_map.cpp"

struct EulerTourTree {
    struct SubtreeInfo {
        int size;
        long long sum;
    };

    using U = unsigned long long;

    struct Node {
        int child[2] = {-1, -1}, parent = -1, count = 0;
        U sum = 0, lazy = 0;
    };

    int n;
    vector<Node> nodes;
    int free_head = -1;
    HashMap<uint64_t, int> edges;

    explicit EulerTourTree(const vector<long long> &values) : n(values.size()) {
        nodes.reserve(3 * (size_t)n);
        nodes.resize(n);
        for (int v = 0; v < n; ++v) {
            nodes[v].count = 1;
            nodes[v].sum = values[v];
        }
    }

    bool connected(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return true;
        splay(u);
        splay(v);
        return nodes[u].parent != -1;
    }

    bool link(int u, int v) {
        if (connected(u, v)) return false;
        int before_v = take_left(v);
        int rotated_v = merge(v, before_v);
        int forward = new_edge(), backward = forward + 1;
        edges[edge_key(u, v)] = forward;
        if (u > v) swap(forward, backward);
        attach_edge(forward, nodes[u].child[0], rotated_v);
        attach_edge(backward, forward, -1);
        nodes[u].child[0] = backward;
        nodes[backward].parent = u;
        add(u, rotated_v);
        return true;
    }

    bool cut(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        auto key = edge_key(u, v);
        auto edge = edges.find(key);
        if (!edge) return false;
        int a = *edge, b = a + 1;
        splay(b);
        splay(a, b);
        int side = nodes[b].child[1] == a;
        int middle = nodes[a].child[side ^ 1];
        if (side) swap(a, b);
        int prefix = nodes[a].child[0], suffix = nodes[b].child[1];
        nodes[middle].parent = -1;
        if (prefix != -1) nodes[prefix].parent = -1;
        if (suffix != -1) nodes[suffix].parent = -1;
        merge(suffix, prefix);
        nodes[*edge].child[0] = free_head;
        free_head = *edge;
        edges.erase(key);
        return true;
    }

    void subtree_add(int v, int p, long long delta) {
        if (p == -1) {
            assert(0 <= v && v < n);
            splay(v);
            apply(v, delta);
            return;
        }
        auto [a, b, wrap] = expose_subtree(v, p);
        U diff = apply(nodes[a].child[1], delta);
        nodes[a].sum += diff;
        nodes[b].sum += diff + apply(wrap, delta);
    }

    SubtreeInfo subtree_info(int v, int p) {
        if (p == -1) {
            assert(0 <= v && v < n);
            splay(v);
            return {nodes[v].count, signed_sum(nodes[v].sum)};
        }
        auto [a, b, wrap] = expose_subtree(v, p);
        int r = nodes[a].child[1];
        return {count(r) + count(wrap), signed_sum(sum(r) + sum(wrap))};
    }

    long long subtree_sum(int v, int p) {
        return subtree_info(v, p).sum;
    }

    void vertex_add(int v, long long delta) {
        assert(0 <= v && v < n);
        splay(v);
        nodes[v].sum += delta;
    }

    long long get(int v) {
        assert(0 <= v && v < n);
        splay(v);
        return signed_sum(nodes[v].sum - sum(nodes[v].child[0]) - sum(nodes[v].child[1]));
    }

private:
    static uint64_t edge_key(int u, int v) {
        return (uint64_t(min(u, v)) << 32) | uint32_t(max(u, v));
    }

    int new_edge() {
        if (free_head == -1) {
            int v = nodes.size();
            nodes.emplace_back();
            nodes.emplace_back();
            return v;
        }
        int v = free_head;
        free_head = nodes[v].child[0];
        nodes[v] = nodes[v + 1] = Node{};
        return v;
    }

    U apply(int v, U delta) {
        if (v == -1 || nodes[v].count == 0) return 0;
        U diff = delta * nodes[v].count;
        nodes[v].sum += diff;
        nodes[v].lazy += delta;
        return diff;
    }

    void push(int v) {
        if (nodes[v].lazy == 0) return;
        apply(nodes[v].child[0], nodes[v].lazy);
        apply(nodes[v].child[1], nodes[v].lazy);
        nodes[v].lazy = 0;
    }

    static long long signed_sum(U x) {
        if (x <= U(numeric_limits<long long>::max())) return (long long)x;
        return -1 - (long long)~x;
    }

    int count(int v) const { return v == -1 ? 0 : nodes[v].count; }
    U sum(int v) const { return v == -1 ? 0 : nodes[v].sum; }

    void add(int v, int child) {
        nodes[v].count += nodes[child].count;
        nodes[v].sum += nodes[child].sum;
    }

    void subtract(int v, int child) {
        nodes[v].count -= nodes[child].count;
        nodes[v].sum -= nodes[child].sum;
    }

    void rotate(int v, int p, int dir) {
        int child = nodes[v].child[dir ^ 1];
        nodes[v].child[dir ^ 1] = p;
        nodes[p].child[dir] = child;
        nodes[p].parent = v;
        int size = nodes[p].count;
        U total = nodes[p].sum;
        subtract(p, v);
        if (child != -1) {
            add(p, child);
            nodes[child].parent = p;
        }
        nodes[v].count = size;
        nodes[v].sum = total;
    }

    void splay(int v, int top = -1) {
        if (nodes[v].parent == top) {
            push(v);
            return;
        }
        while (nodes[v].parent != top) {
            int p = nodes[v].parent, g = nodes[p].parent;
            int dir = nodes[p].child[1] == v;
            int old = p, parent = g;
            if (g != top) push(g);
            push(p);
            push(v);
            if (g != top) {
                old = g;
                parent = nodes[g].parent;
                int side = nodes[g].child[1] == p;
                if (side == dir) rotate(p, g, side);
                else {
                    rotate(v, p, dir);
                    p = g;
                    dir = side;
                }
            }
            rotate(v, p, dir);
            nodes[v].parent = parent;
            if (parent != -1) nodes[parent].child[nodes[parent].child[1] == old] = v;
        }
    }

    int take_left(int v) {
        int child = nodes[v].child[0];
        nodes[v].child[0] = -1;
        if (child != -1) {
            nodes[child].parent = -1;
            subtract(v, child);
        }
        return child;
    }

    void attach_edge(int v, int left, int right) {
        nodes[v].child[0] = left;
        nodes[v].child[1] = right;
        if (left != -1) nodes[left].parent = v;
        if (right != -1) nodes[right].parent = v;
        nodes[v].count = count(left) + count(right);
        nodes[v].sum = sum(left) + sum(right);
    }

    tuple<int, int, int> expose_subtree(int v, int p) {
        assert(0 <= v && v < n && 0 <= p && p < n);
        auto edge = edges.find(edge_key(v, p));
        assert(edge);
        int a = *edge, b = a + 1;
        if (p > v) swap(a, b);
        splay(b);
        splay(a, b);
        int wrap = nodes[b].child[1] == a ? nodes[b].child[0] : -1;
        return {a, b, wrap};
    }

    int merge(int a, int b) {
        if (a == -1 || b == -1) return a == -1 ? b : a;
        int v = a;
        while (nodes[v].child[1] != -1) v = nodes[v].child[1];
        splay(v);
        nodes[v].child[1] = b;
        nodes[b].parent = v;
        add(v, b);
        return v;
    }
};

#endif

/**
 * @brief 動的な木の部分木加算・部分木和(Euler Tour Tree)
 */
