#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/dynamic_tree/link_cut_tree.cpp"

struct Monoid {
    using T = string;
    static T f(const T &a, const T &b) { return a + b; }
    static T e() { return ""; }
};

struct Forest {
    int n;
    vector<vector<bool>> edge;
    vector<int> roots;
    vector<string> values;
    Forest(int n) : n(n), edge(n, vector<bool>(n)), roots(n), values(n) {
        iota(roots.begin(), roots.end(), 0);
    }
    vector<int> path(int u, int v) const {
        vector<int> parent(n, -1), order{u};
        parent[u] = u;
        for (int i = 0; i < (int)order.size(); ++i) for (int w = 0; w < n; ++w) {
            if (edge[order[i]][w] && parent[w] == -1) {
                parent[w] = order[i];
                order.push_back(w);
            }
        }
        if (parent[v] == -1) return {};
        vector<int> result{v};
        while (v != u) result.push_back(v = parent[v]);
        reverse(result.begin(), result.end());
        return result;
    }
    void evert(int u) {
        int previous = roots[u];
        for (int &root : roots) if (root == previous) root = u;
    }
    bool link(int u, int v) {
        evert(u);
        if (roots[u] == roots[v]) return false;
        int target = roots[v];
        for (int &root : roots) if (root == u) root = target;
        edge[u][v] = edge[v][u] = true;
        return true;
    }
    bool cut(int u, int v) {
        evert(u);
        if (!edge[u][v]) return false;
        edge[u][v] = edge[v][u] = false;
        for (int w = 0; w < n; ++w) if (!path(v, w).empty()) roots[w] = v;
        return true;
    }
};

inline bool same_node(const LinkCutTree<Monoid>::Node &a, const LinkCutTree<Monoid>::Node &b) {
    return a.sz == b.sz && a.rev == b.rev &&
           tie(a.child[0], a.child[1], a.p, a.val, a.sum, a.rsum) ==
           tie(b.child[0], b.child[1], b.p, b.val, b.sum, b.rsum);
}

inline void check_get(const LinkCutTree<Monoid> &lct, const Forest &forest) {
    auto before = lct.nodes;
    for (int x = 0; x < forest.n; ++x) assert(lct.get(x) == forest.values[x]);
    for (int x = 0; x < forest.n; ++x) {
        assert(same_node(before[x], lct.nodes[x]));
    }
}

inline void compare_edges(bool actual, bool expected) {
    assert(actual == expected);
}

inline void pending_reverse_check() {
    LinkCutTree<Monoid> lct(9);
    Forest forest(9);
    for (int x = 0; x < 9; ++x) {
        forest.values[x] = string(1, 'a' + x);
        lct.set(x, forest.values[x]);
    }
    for (auto [u, v] : vector<pair<int, int>>{{0, 1}, {1, 2}, {2, 3}, {3, 4}, {2, 5}, {5, 6}, {5, 7}, {7, 8}})
        compare_edges(lct.link(u, v), forest.link(u, v));
    for (int root : {0, 8, 4, 6}) {
        lct.evert(root);
        forest.evert(root);
        int top = root;
        while (!lct.is_root(top)) top = lct.nodes[top].p;
        assert(lct.nodes[top].rev);
        check_get(lct, forest);
        for (int x : {root, 2, 8, 1, 5}) {
            forest.values[x] += 'x';
            lct.set(x, forest.values[x]);
        }
        check_get(lct, forest);
        for (int x = 0; x < 9; ++x) assert(lct.get_root(x) == root);
        for (int u = 0; u < 9; ++u) for (int v = 0; v < 9; ++v) {
            string expected;
            for (int x : forest.path(u, v)) expected += forest.values[x];
            forest.evert(u);
            auto actual = lct.fold(u, v);
            assert(actual == expected);
        }
        compare_edges(lct.cut(2, 5), forest.cut(2, 5));
        for (int x : {2, 5, 6}) {
            forest.values[x] += 'y';
            lct.set(x, forest.values[x]);
        }
        for (int x = 0; x < 9; ++x) assert(lct.get_root(x) == forest.roots[x]);
        compare_edges(lct.link(2, 5), forest.link(2, 5));
        string expected;
        for (int x : forest.path(4, 8)) expected += forest.values[x];
        forest.evert(4);
        auto actual = lct.fold(4, 8);
        assert(actual == expected);
    }
}

inline void self_check() {
    mt19937 rng(174);
    for (int tc = 0; tc < 180; ++tc) {
        int n = 1 + rng() % 24;
        LinkCutTree<Monoid> lct(n);
        LinkCutTree<> light(n);
        Forest forest(n);
        auto link = [&](int u, int v) {
            bool expected = forest.link(u, v);
            compare_edges(lct.link(u, v), expected);
            compare_edges(light.link(u, v), expected);
        };
        for (int v = 0; v < n; ++v) {
            forest.values[v] = string(1, 'a' + v);
            lct.set(v, forest.values[v]);
            if (v && rng() % 2) {
                int u = rng() % v;
                link(u, v);
            }
        }
        for (int step = 0; step < 250; ++step) {
            int u = rng() % n, v = rng() % n;
            int op = rng() % 6;
            if (op == 0) {
                link(u, v);
            } else if (op == 1) {
                vector<pair<int, int>> edges;
                for (int a = 0; a < n; ++a) for (int b = a + 1; b < n; ++b)
                    if (forest.edge[a][b]) edges.emplace_back(a, b);
                if (!edges.empty() && rng() % 2) tie(u, v) = edges[rng() % edges.size()];
                if (rng() % 2) swap(u, v);
                bool expected = forest.cut(u, v);
                compare_edges(lct.cut(u, v), expected);
                compare_edges(light.cut(u, v), expected);
            } else if (op == 2) {
                forest.evert(u);
                lct.evert(u);
                light.evert(u);
            } else if (op == 3) {
                for (int x : {u, v, int(rng() % n)}) {
                    forest.values[x] = string(1, 'a' + rng() % 26);
                    lct.set(x, forest.values[x]);
                }
            } else if (op == 4) {
                auto path = forest.path(u, v);
                if (!path.empty()) {
                    forest.evert(u);
                    int d = lct.dist(u, v);
                    assert(d == (int)path.size() - 1);
                    int other = light.dist(u, v);
                    assert(other == d);
                }
            }
            auto path = forest.path(u, v);
            int length = (int)path.size();
            int k = step % 5 == 0 ? -1 : step % 5 == 1 ? 0 : step % 5 == 2 ? length - 1 : step % 5 == 3 ? length : rng() % (n + 1);
            int at = light.jump(u, v, k);
            assert(at == (0 <= k && k < length ? path[k] : -1));
            if (k < 0) {
                auto before = lct.nodes;
                assert(lct.jump(u, v, k) == -1);
                for (int x = 0; x < n; ++x) {
                    assert(same_node(before[x], lct.nodes[x]));
                }
            } else {
                forest.evert(u);
                int expected = k < length ? path[k] : -1;
                int actual = lct.jump(u, v, k);
                assert(actual == expected);
            }
            for (int x = 0; x < n; ++x) {
                assert(lct.get_root(x) == forest.roots[x]);
                assert(light.get_root(x) == forest.roots[x]);
            }
            assert(lct.connected(u, v) == !path.empty());
            assert(light.connected(u, v) == !path.empty());
            check_get(lct, forest);
            auto root_u = forest.path(forest.roots[u], u);
            int parent = root_u.size() == 1 ? -1 : root_u[root_u.size() - 2];
            assert(lct.parent(u) == parent && light.parent(u) == parent);
            int ancestor = -1;
            if (!path.empty()) {
                auto root_v = forest.path(forest.roots[v], v);
                for (int i = 0; i < (int)min(root_u.size(), root_v.size()) && root_u[i] == root_v[i]; ++i)
                    ancestor = root_u[i];
            }
            assert(lct.lca(u, v) == ancestor);
            assert(light.lca(u, v) == ancestor);
            if (!path.empty()) {
                string expected;
                for (int x : path) expected += forest.values[x];
                forest.evert(u);
                auto actual = lct.fold(u, v);
                assert(actual == expected);
                reverse(expected.begin(), expected.end());
                forest.evert(v);
                light.evert(v);
                actual = lct.fold(v, u);
                assert(actual == expected);
            }
        }
    }
}

template <class M>
inline void connection_check() {
    LinkCutTree<M> lct(6);
    for (auto [u, v] : vector<pair<int, int>>{{1, 0}, {2, 0}, {3, 1}, {5, 4}}) {
        bool linked = lct.link(u, v);
        assert(linked);
    }
    for (int root : {0, 3, 2, 1}) {
        lct.evert(root);
        for (int u = 0; u < 6; ++u) for (int v = 0; v < 6; ++v) {
            bool same = (u < 4) == (v < 4);
            assert(lct.connected(u, v) == same);
            int ancestor = lct.lca(u, v);
            assert((ancestor != -1) == same);
            if (u == v) assert(ancestor == u);
            assert(lct.get_root(u) == (u < 4 ? root : 4));
        }
        bool linked = lct.link(root, root);
        assert(!linked && lct.get_root(0) == root);
        linked = lct.link(2, 3);
        assert(!linked && lct.get_root(0) == 2);
    }
    bool linked = lct.link(3, 4);
    assert(linked && lct.get_root(0) == 4);
    bool cut = lct.cut(3, 4);
    assert(cut && !lct.connected(0, 4) && lct.lca(0, 4) == -1);
}

inline void batch_check() {
    constexpr int n = 48;
    mt19937 rng(63201);
    LinkCutTree<Monoid> tree(n);
    Forest forest(n);
    for (int i = 0; i < n; ++i) {
        forest.values[i] = string(1, 'a' + i % 26);
        tree.set(i, forest.values[i]);
        if (i == 0 || i == 32 || i == n - 1) continue;
        int p = i < 16 || i > 32 ? i - 1 : int(rng() % i);
        compare_edges(tree.link(i, p), forest.link(i, p));
    }
    for (int rep = 0; rep < 12; ++rep) {
        for (int j = 0; j < 1500; ++j) {
            int u = rng() % n, v = rng() % n;
            auto path = forest.path(u, v);
            int length = path.size();
            int k = j % 17 == 0 ? INT_MAX : j % 19 == 0 ? -1 : int(rng() % (length + 1));
            int result = tree.jump(u, v, k);
            if (k >= 0) forest.evert(u);
            assert(result == (0 <= k && k < length ? path[k] : -1));
            if (length && j % 5 == 0) {
                int d = tree.dist(u, v);
                forest.evert(u);
                assert(d == length - 1);
            }
            if (j > 1200) {
                assert(tree.connected(u, v) == bool(length));
                assert(tree.get_root(u) == forest.roots[u]);
            }
        }
        for (int v = 0; v < n; ++v) assert(tree.get_root(v) == forest.roots[v]);
        int u = rep % 2 == 0 ? 30 : 42;
        int v = rep % 2 == 0 ? 42 : 30;
        if (rep % 2 == 0) compare_edges(tree.link(u, v), forest.link(u, v));
        else compare_edges(tree.cut(u, v), forest.cut(u, v));
        int root = rng() % n;
        tree.evert(root);
        forest.evert(root);
        tree.set(u, forest.values[u] += "x");
        string word;
        for (int x : forest.path(u, u < 32 ? 0 : 32)) word += forest.values[x];
        auto result = tree.fold(u, u < 32 ? 0 : 32);
        forest.evert(u);
        assert(result == word);
    }
}

inline void distance_check() {
    LinkCutTree<> tree(64);
    for (int i = 1; i < 64; ++i) {
        if (i != 32) compare_edges(tree.link(i, i - 1), true);
    }
    for (int q = 0; q < 2048; ++q) {
        int u = (q * 13) % 64, v = (u & 32) + q / 64;
        int d = tree.dist(u, v);
        assert(d == abs(u - v));
        assert(tree.get_root(v) == u);
    }
    int k = tree.jump(9, 41, 0);
    assert(k == -1);
    assert(tree.get_root(31) == 9 && tree.get_root(32) == (2047 * 13) % 64);
    assert(tree.parent(32) == 33 && tree.parent(31) == 30);
    compare_edges(tree.link(31, 32), true);
    assert(tree.dist(0, 63) == 63);
    compare_edges(tree.cut(15, 16), true);
    assert(!tree.connected(0, 63));
}

inline void rotation_check() {
    LinkCutTree<Monoid> lct(3);
    lct.set(0, "ab");
    lct.set(1, "cd");
    lct.set(2, "ef");
    lct.link(1, 0);
    lct.link(2, 1);
    lct.expose(2);
    int x = lct.nodes[2].child[0];
    lct.push(x);
    lct.rotate(x);
    assert(lct.is_root(x));
    assert(lct.nodes[x].sz == 3);
    assert(lct.nodes[x].sum == "abcdef");
    assert(lct.nodes[x].rsum == "efcdab");
    for (int i = 0; i < 64; ++i) {
        int mid = lct.jump(0, 2, 1);
        assert(mid == 1);
    }
    lct.reverse(x);
    int mid = lct.jump(0, 2, 1);
    assert(mid == 1);
    string s = lct.fold(0, 2);
    assert(s == "abcdef");
}

struct Endpoints {
    struct T {
        long long first, last;
        int count;
        T(long long a, long long b, int n) : first(a), last(b), count(n) {}
    };
    static T e() { return T(0, 0, 0); }
    static T f(const T &a, const T &b) {
        if (!a.count) return b;
        if (!b.count) return a;
        return T(a.first, b.last, a.count + b.count);
    }
};

inline void chain_check() {
    LinkCutTree<Endpoints> empty(0);
    LinkCutTree<> plain(0);
    assert(plain.nodes.empty());
    assert(empty.nodes.empty());
    int n = 200000;
    LinkCutTree<Endpoints> lct(n);
    LinkCutTree<> light(n);
    for (int i = 0; i < n; ++i) {
        long long value = i == 0 ? LLONG_MIN : i == n - 1 ? LLONG_MAX : i;
        lct.set(i, {value, value, 1});
        if (i) {
            compare_edges(lct.link(i - 1, i), true);
            compare_edges(light.link(i - 1, i), true);
        }
    }
    auto forward = lct.fold(0, n - 1);
    auto backward = lct.fold(n - 1, 0);
    assert(forward.count == n && forward.first == LLONG_MIN && forward.last == LLONG_MAX);
    assert(backward.count == n && backward.first == LLONG_MAX && backward.last == LLONG_MIN);
    for (int k : {INT_MIN, -1, 0, 1, n / 2, n - 1, n, INT_MAX}) {
        lct.evert(n - 1);
        int actual = lct.jump(0, n - 1, k);
        assert(actual == (k < 0 || n <= k ? -1 : k));
        light.evert(n - 1);
        int other = light.jump(0, n - 1, k);
        assert(other == actual);
        assert(light.get_root(n / 2) == (k < 0 ? n - 1 : 0));
        assert(lct.get_root(n / 2) == (k < 0 ? n - 1 : 0));
    }
    compare_edges(lct.cut(n - 1, 0), false);
    assert(lct.get_root(0) == n - 1);
    compare_edges(lct.link(1, n - 1), false);
    assert(lct.get_root(n - 1) == 1);
    compare_edges(lct.cut(n / 2, n / 2 - 1), true);
    int actual = lct.jump(0, n - 1, 0);
    assert(actual == -1 && lct.get_root(1) == 0);
    assert(lct.lca(0, n - 1) == -1);
}

int main() {
    LinkCutTree<Monoid> from_vec(vector<string>{"a", "b", "c"});
    assert(from_vec.get(0) == "a" && from_vec.get(1) == "b" && from_vec.get(2) == "c");
    compare_edges(from_vec.link(0, 1), true);
    compare_edges(from_vec.link(1, 2), true);
    assert(from_vec.fold(0, 2) == "abc");
    chain_check();
    connection_check<Monoid>();
    connection_check<void>();
    rotation_check();
    distance_check();
    batch_check();
    pending_reverse_check();
    self_check();
}
