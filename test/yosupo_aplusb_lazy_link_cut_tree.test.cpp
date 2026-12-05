#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/dynamic_tree/lazy_link_cut_tree.cpp"

struct PathComposite {
    using S = pair<uint64_t, uint64_t>;
    struct F {
        uint64_t mul, add;
    };
    static S op(S l, S r) { return {r.first * l.first, r.first * l.second + r.second}; }
    static S e() { return {1, 0}; }
    static S mapping(F f, S x) { return {x.first, f.mul * x.second + f.add * (x.first - 1)}; }
    static F composition(F f, F g) { return {f.mul * g.mul, f.mul * g.add + f.add}; }
    static F id() { return {1, 0}; }
};

struct ForestCheck {
    LazyLinkCutTree<PathComposite> tree;
    vector<vector<bool>> edge;
    vector<uint64_t> values;

    explicit ForestCheck(int n) : tree(n, {2, 0}), edge(n, vector<bool>(n)), values(n) {}

    vector<int> path(int u, int v) const {
        vector<int> parent(values.size(), -1), queue{u};
        parent[u] = u;
        for (size_t i = 0; i < queue.size(); ++i) {
            int x = queue[i];
            for (int y = 0; y < (int)values.size(); ++y) {
                if (edge[x][y] && parent[y] == -1) {
                    parent[y] = x;
                    queue.push_back(y);
                }
            }
        }
        if (parent[v] == -1) return {};
        vector<int> result{v};
        while (result.back() != u) result.push_back(parent[result.back()]);
        reverse(result.begin(), result.end());
        return result;
    }

    void link(int u, int v) {
        bool expected = path(u, v).empty();
        bool linked = tree.link(u, v);
        assert(linked == expected);
        if (expected) edge[u][v] = edge[v][u] = true;
    }

    void cut(int u, int v) {
        bool removed = tree.cut(u, v);
        assert(removed == edge[u][v]);
        edge[u][v] = edge[v][u] = false;
    }

    void set(int v, uint64_t x) {
        values[v] = x;
        tree.set(v, {2, x});
    }

    void apply(int u, int v, PathComposite::F f) {
        tree.apply(u, v, f);
        for (int x : path(u, v)) values[x] = f.mul * values[x] + f.add;
    }

    void check_fold(const vector<int> &vertices) {
        uint64_t scale = 1, offset = 0;
        for (int x : vertices) {
            scale *= 2;
            offset = 2 * offset + values[x];
        }
        auto actual = tree.fold(vertices.front(), vertices.back());
        assert(actual == make_pair(scale, offset));
    }

    void check_all() {
        for (int u = 0; u < (int)values.size(); ++u) {
            auto actual = tree.get(u);
            assert(actual == PathComposite::S(2, values[u]));
            for (int v = 0; v < (int)values.size(); ++v) {
                auto vertices = path(u, v);
                if (!vertices.empty()) check_fold(vertices);
            }
        }
    }
};

int main() {
    ForestCheck chain(8);
    for (int i = 1; i < 8; ++i) {
        chain.link(i - 1, i);
        chain.set(i, i);
    }
    chain.apply(0, 7, {2, 3});
    chain.apply(7, 0, {3, 1});
    chain.tree.evert(3);
    chain.apply(6, 2, {0, 4});
    chain.apply(2, 6, {5, 2});
    chain.cut(4, 5);
    chain.link(0, 7);
    chain.set(3, 42);
    chain.check_all();

    mt19937 rng(545);
    for (int trial = 0; trial < 64; ++trial) {
        int n = 1 + rng() % 20;
        ForestCheck forest(n);
        for (int v = 1; v < n; ++v) forest.link(v, rng() % v);
        for (int step = 0; step < 600; ++step) {
            int u = rng() % n, v = rng() % n;
            auto vertices = forest.path(u, v);
            switch (rng() % 8) {
            case 0:
                forest.link(u, v);
                break;
            case 1:
                if (vertices.size() > 1 && rng() % 2) v = vertices[1];
                forest.cut(u, v);
                break;
            case 2:
                forest.tree.evert(v);
                break;
            case 3:
                forest.set(v, rng());
                break;
            case 4: {
                auto value = forest.tree.get(v);
                assert(value == PathComposite::S(2, forest.values[v]));
                break;
            }
            case 5:
                if (!vertices.empty()) {
                    forest.check_fold(vertices);
                    reverse(vertices.begin(), vertices.end());
                    forest.check_fold(vertices);
                }
                break;
            default:
                if (!vertices.empty()) forest.apply(u, v, {rng() % 4, rng()});
            }
        }
        forest.check_all();
    }
}
