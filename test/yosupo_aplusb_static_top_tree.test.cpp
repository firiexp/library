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

void check(const Edges &edges, int root, mt19937 &rng) {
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
    HeavyLightDecomposition hld(graph);
    hld.build({root});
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
        assert(tree.all_prod().a == recompute(recompute, root, -1));
        assert(AffineSum::calls == 0);
    }
}

void check_nested_branches() {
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
    hld.build({root});
    AffineSum::calls = 0;
    StaticTopTree<AffineSum> tree(hld, vector<AffineSum::Value>(n, {1, 1}));
    assert(AffineSum::calls <= 3 * n);
    int bits = 32 - __builtin_clz((unsigned)n);
    for (int v = 0; v < n; ++v) {
        AffineSum::calls = 0;
        tree.set(v, {2, 1});
        assert(tree.all_prod().a == (unsigned)(n + v + 1));
        assert(AffineSum::calls <= 8 * bits);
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
}
