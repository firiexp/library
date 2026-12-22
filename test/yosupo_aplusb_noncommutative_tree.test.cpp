#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/unionfind/weightedunionfind.cpp"
#include "../tree/subtree/rerooting.cpp"

struct Permutations {
    using T = array<int, 4>;
    static T e() { return {0, 1, 2, 3}; }
    static T op(T a, T b) {
        T c;
        for (int i = 0; i < 4; ++i) c[i] = a[b[i]];
        return c;
    }
    static T inv(T a) {
        T b;
        for (int i = 0; i < 4; ++i) b[a[i]] = i;
        return b;
    }
};

void unionfind_check() {
    using G = Permutations;
    WeightedUnionFind<G> minimal(4);
    G::T b{1, 0, 2, 3}, c{0, 2, 1, 3};
    minimal.unite(0, 1, G::e());
    minimal.unite(2, 3, b);
    minimal.unite(0, 2, c);
    assert(minimal.diff(0, 3) == G::op(c, b));
    assert(minimal.diff(2, 3) == b);
    mt19937 rng(28);
    for (int n = 1; n <= 40; ++n) {
        vector<G::T> potential(n, G::e());
        for (auto &p : potential) shuffle(p.begin(), p.end(), rng);
        vector<int> component(n);
        iota(component.begin(), component.end(), 0);
        WeightedUnionFind<G> uf(n);
        auto difference = [&](int u, int v) {
            return G::op(G::inv(potential[u]), potential[v]);
        };
        for (int step = 0; step < 100; ++step) {
            // Force the single-vertex component to join a larger one.
            int u = rng() % n, v = rng() % n;
            if (n >= 3 && step == 0) u = 1, v = 2;
            if (n >= 3 && step == 1) u = 0, v = 1;
            bool distinct = component[u] != component[v];
            auto result = uf.unite(u, v, difference(u, v));
            assert(result && result.merged == distinct);
            int from = component[v], to = component[u];
            for (int &id : component) if (id == from) id = to;
            for (int a = 0; a < n; ++a) {
                assert(uf.size(a) == count(component.begin(), component.end(), component[a]));
                uf.root(a);
                uf.root(a);
                for (int b = 0; b < n; ++b) {
                    assert(uf.same(a, b) == (component[a] == component[b]));
                    if (uf.same(a, b)) assert(uf.diff(a, b) == difference(a, b));
                }
            }
        }
    }
}

struct OrderedTree {
    using T = string;
    using U = string;
    static T e() { return ""; }
    static T f(const T &a, const T &b) { return a + b; }
    static T g(const T &a, const U &edge) { return edge + "(" + a + ")"; }
};

void rerooting_check() {
    ReRooting<OrderedTree> star(4);
    star.add_edge(0, 1, "a");
    star.add_edge(0, 2, "b");
    star.add_edge(0, 3, "c");
    assert(star.solve()[0] == "a()b()c()");
    assert(star.solve()[2] == "b(a()c())");
    mt19937 rng(44);
    for (int n = 0; n < 40; ++n) {
        for (int tc = 0; tc < 100; ++tc) {
            vector<pair<int, int>> edges;
            for (int v = 1; v < n; ++v) edges.emplace_back(rng() % v, v);
            shuffle(edges.begin(), edges.end(), rng);
            ReRooting<OrderedTree> tree(n);
            vector<vector<pair<int, string>>> adj(n);
            const auto& view = tree;
            int index = 0;
            for (auto [u, v] : edges) {
                if ((tc & 1) && u % 2) swap(u, v);
                string x = to_string(u) + ":" + to_string(v);
                string y = to_string(v) + ":" + to_string(u);
                int id = tree.add_edge(u, v, x, y);
                assert(id == index && view.edge_data(id) == make_pair(x, y));
                ++index;
                adj[u].emplace_back(v, x);
                adj[v].emplace_back(u, y);
            }
            auto dfs = [&](auto &&self, int v, int parent) -> string {
                string result;
                for (auto [to, label] : adj[v])
                    if (to != parent) result += label + "(" + self(self, to, v) + ")";
                return result;
            };
            vector<string> expected;
            for (int root = 0; root < n; ++root) expected.push_back(dfs(dfs, root, -1));
            assert(tree.solve() == expected);
            assert(view.solve() == expected);
            for (auto& row : adj) for (auto& e : row) e.second += "x";
            for (int i = 0; i < int(edges.size()); ++i) {
                auto& [x, y] = tree.edge_data(i);
                x += "x";
                y += "x";
            }
            for (int root = 0; root < n; ++root) expected[root] = dfs(dfs, root, -1);
            assert(tree.solve() == expected);
        }
    }
}

template<class V>
struct EdgeMaximum {
    using T = V;
    using U = V;
    static T e() { return numeric_limits<V>::lowest(); }
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, U w) { return max(a, w); }
};

template<class T>
void check_extremes() {
    T lo = numeric_limits<T>::lowest(), hi = numeric_limits<T>::max();
    ReRooting<EdgeMaximum<T>> tree(3);
    int id = tree.add_edge(0, 1, lo, hi);
    tree.add_edge(2, 1, lo);
    assert(tree.solve() == vector<T>({lo, hi, hi}));
    tree.edge_data(id).second = lo;
    assert(tree.solve() == vector<T>(3, lo));
    tree.edge_data(id).first = hi;
    assert(tree.solve() == vector<T>({hi, lo, lo}));
}

struct EdgeSum {
    struct T {
        int value;
        explicit T(int x) : value(x) {}
        T(const T&) = default;
        T& operator=(T&&) = default;
    };
    struct U {
        int value;
        explicit U(int x) : value(x) {}
        U(const U&) = default;
        U& operator=(const U&) = delete;
    };
    inline static int calls;
    static T e() { return T(0); }
    static T f(const T& a, const T& b) { return T(a.value + b.value); }
    static T g(const T& a, const U& w) {
        ++calls;
        return T(a.value + w.value);
    }
};

void check_custom_type() {
    using W = EdgeSum::U;
    ReRooting<EdgeSum> tree(4);
    tree.add_edge(2, 0, W(2), W(5));
    tree.add_edge(1, 0, W(3), W(7));
    tree.add_edge(3, 1, W(11), W(13));
    auto result = tree.solve();
    assert(EdgeSum::calls == 6);
    assert(result[0].value == 25 && result[1].value == 21);
    assert(result[2].value == 22 && result[3].value == 19);
}

struct Farthest {
    using T = long long;
    using U = long long;
    static T e() { return 0; }
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, U b) { return a + b; }
};

void deep_tree_check() {
    const int n = 300000;
    ReRooting<Farthest> tree(n);
    for (int v = 1; v < n; ++v) tree.add_edge(v - 1, v, 1, 2);
    auto result = tree.solve();
    for (int v = 0; v < n; ++v) assert(result[v] == max(2LL * v, (long long)n - 1 - v));
}

int main() {
    unionfind_check();
    rerooting_check();
    check_extremes<bool>();
    check_extremes<signed char>();
    check_extremes<unsigned char>();
    check_extremes<short>();
    check_extremes<unsigned short>();
    check_extremes<int>();
    check_extremes<unsigned>();
    check_extremes<long long>();
    check_extremes<unsigned long long>();
    check_custom_type();
    deep_tree_check();
}
