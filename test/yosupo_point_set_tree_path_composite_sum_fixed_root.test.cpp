#define PROBLEM "https://judge.yosupo.jp/problem/point_set_tree_path_composite_sum_fixed_root"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using uint = unsigned int;
using ull = unsigned long long;
const int MOD = 998244353;

#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../tree/subtree/static_top_tree.cpp"

struct PathSum {
    struct Value { mint a, b = 1, c = 0; };
    struct Point { mint sum, count; };
    struct Path { Point total; mint b, c; };

    static Point rake(Point x, Point y) {
        return {x.sum + y.sum, x.count + y.count};
    }
    static Path add_vertex(Point children, Value v) {
        mint count = children.count + 1;
        return {{v.b * (children.sum + v.a) + v.c * count, count}, v.b, v.c};
    }
    static Path vertex(Value v) { return add_vertex({0, 0}, v); }
    static Point add_edge(Path p) { return p.total; }
    static Path compress(Path upper, Path lower) {
        Point child = lower.total;
        child.sum = upper.b * child.sum + upper.c * child.count;
        return {rake(upper.total, child), upper.b * lower.b, upper.b * lower.c + upper.c};
    }
};

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<PathSum::Value> values(n);
    for (auto &v : values) sc.read(v.a);
    struct Edge { int u, v; mint b, c; };
    vector<Edge> edges(n - 1);
    HeavyLightDecomposition hld(n);
    for (auto &e : edges) {
        sc.read(e.u, e.v, e.b, e.c);
        hld.add_edge(e.u, e.v);
    }
    hld.build();
    vector<int> child(n - 1);
    for (int i = 0; i < n - 1; ++i) {
        auto e = edges[i];
        int v = hld.par[e.u] == e.v ? e.u : e.v;
        child[i] = v;
        values[v].b = e.b;
        values[v].c = e.c;
    }
    StaticTopTree<PathSum> tree(hld, values);
    while (q--) {
        int type, id;
        sc.read(type, id);
        int v = id;
        if (type == 0) {
            sc.read(values[v].a);
        } else {
            v = child[id];
            sc.read(values[v].b, values[v].c);
        }
        tree.set(v, values[v]);
        pr.println(tree.all_prod().total.sum.val);
    }
}
