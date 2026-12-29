#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/subtree/static_top_tree.cpp"

struct AffineSum {
    struct Value { uint32_t a, b; };
    using Path = Value;
    using Point = uint32_t;
    static inline int calls = 0;

    static Path vertex(Value v) {
        ++calls;
        return v;
    }
    static Path add_vertex(Point children, Value v) {
        ++calls;
        return {v.a + v.b * children, v.b};
    }
    static Point add_edge(Path p) {
        ++calls;
        return p.a;
    }
    static Point rake(Point x, Point y) {
        ++calls;
        return x + y;
    }
    static Path compress(Path upper, Path lower) {
        ++calls;
        return {upper.a + upper.b * lower.a, upper.b * lower.b};
    }
};

using Edges = vector<pair<int, int>>;

inline void check(const Edges &edges, int root, mt19937 &rng) {
    int n = edges.size() + 1;
    vector<vector<int>> graph(n);
    for (auto [v, u] : edges) {
        graph[v].push_back(u);
        graph[u].push_back(v);
    }
    auto random_value = [&]() -> AffineSum::Value {
        return {uint32_t(rng()), uint32_t(rng() % 7)};
    };
    vector<AffineSum::Value> values(n);
    generate(values.begin(), values.end(), random_value);
    HeavyLightDecomposition hld(graph, root);
    AffineSum::calls = 0;
    StaticTopTree<AffineSum> tree(hld, values);
    assert(AffineSum::calls <= 3 * n);
    auto recompute = [&](auto &&self, int v, int parent) -> uint32_t {
        uint32_t sum = 0;
        for (int u : graph[v]) if (u != parent) sum += self(self, u, v);
        return values[v].a + values[v].b * sum;
    };
    for (int step = 0; step <= 2 * n; ++step) {
        if (step > 0) {
            int v = step <= n ? step - 1 : int(rng() % n);
            values[v] = random_value();
            tree.set(v, values[v]);
        }
        AffineSum::calls = 0;
        assert(tree.all_query().a == recompute(recompute, root, -1));
        assert(AffineSum::calls == 0);
    }
}

inline void check_nested_branches() {
    Edges edges;
    int n = 1, root = 0;
    while (n < 20000) {
        int size = n;
        int next_root = n++;
        edges.emplace_back(next_root, root);
        root = next_root;
        int tail = root;
        for (int i = 0; i <= size; ++i) {
            edges.emplace_back(tail, n);
            tail = n++;
        }
        for (int i = 0; i < size; ++i) edges.emplace_back(root, n++);
    }
    HeavyLightDecomposition hld(n);
    for (auto [v, u] : edges) hld.add_edge(v, u);
    hld.build(root);
    AffineSum::calls = 0;
    StaticTopTree<AffineSum> tree(hld, vector<AffineSum::Value>(n, {1, 1}));
    assert(AffineSum::calls <= 3 * n);
    int bits = 0;
    for (int i = n; i; i >>= 1) ++bits;
    for (int v = 0; v < n; ++v) {
        AffineSum::calls = 0;
        tree.set(v, {2, 1});
        assert(tree.all_query().a == (unsigned)(n + v + 1));
        assert(AffineSum::calls <= 8 * bits);
    }
}

struct MoveOnlySum {
    using Value = unique_ptr<int>;
    using Path = Value;
    using Point = Value;
    static Path vertex(const Value &x) { return make_unique<int>(*x); }
    static Path add_vertex(const Point &a, const Value &x) { return make_unique<int>(*a + *x); }
    static Point add_edge(const Path &x) { return vertex(x); }
    static Point rake(const Point &a, const Point &b) { return add_vertex(a, b); }
    static Path compress(const Path &a, const Path &b) { return add_vertex(a, b); }
};

inline void check_powers() {
    for (int k : {1, 4, 7, 12, 15}) {
        for (int n = (1 << k) - 1; n <= (1 << k) + 1; ++n) {
            for (int shape = 0; shape < 3; ++shape) {
                HeavyLightDecomposition hld(n);
                for (int i = 1; i < n; ++i) {
                    int p = shape == 0 ? 0 : shape == 1 ? i - 1 : (i - 1) / 3;
                    hld.add_edge(i, p);
                }
                hld.build();
                AffineSum::calls = 0;
                StaticTopTree<AffineSum> tree(hld, vector<AffineSum::Value>(n, {1, 1}));
                assert(AffineSum::calls <= 3 * n);
                auto copy = tree;
                for (int v : {0, n - 1, n / 2}) {
                    AffineSum::calls = 0;
                    copy.set(v, {2, 1});
                    assert(copy.all_query().a == unsigned(n + 1));
                    assert(AffineSum::calls <= 8 * (k + 1));
                    copy.set(v, {1, 1});
                }
                assert(tree.all_query().a == unsigned(n));
                if (k > 7) continue;
                vector<MoveOnlySum::Value> values;
                for (int i = 0; i < n; ++i) values.push_back(make_unique<int>(1));
                StaticTopTree<MoveOnlySum> other(hld, std::move(values));
                for (int i = 0; i < n; ++i) {
                    other.set(i, make_unique<int>(2));
                    assert(*other.all_query() == n + i + 1);
                }
            }
        }
    }
}

int main() {
    mt19937 rng(542);
    for (int n = 1; n <= 64; ++n) {
        for (int shape = 0; shape < 9; ++shape) {
            Edges edges;
            for (int v = 1; v < n; ++v) {
                int p;
                if (shape == 0) p = v - 1;
                else if (shape == 1) p = 0;
                else if (shape == 2) p = (v - 1) / 2;
                else if (shape == 3) p = min(v - 1, n / 2);
                else if (shape == 4) p = v <= n / 2 ? v - 1 : v - n / 2 - 1;
                else p = rng() % v;
                edges.emplace_back(p, v);
            }
            shuffle(edges.begin(), edges.end(), rng);
            check(edges, shape % 2 ? 0 : rng() % n, rng);
        }
    }
    check_nested_branches();
    check_powers();
}
