#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../tree/dynamic_tree/lazy_link_cut_tree.cpp"

struct PathComposite {
    using T = pair<uint64_t, uint64_t>;
    struct L {
        uint64_t mul, add;
    };
    static T f(T l, T r) { return {r.first * l.first, r.first * l.second + r.second}; }
    static T e() { return {1, 0}; }
    static T g(T x, L act) { return {x.first, act.mul * x.second + act.add * (x.first - 1)}; }
    static L h(L old_act, L new_act) { return {new_act.mul * old_act.mul, new_act.mul * old_act.add + new_act.add}; }
    static L l() { return {1, 0}; }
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

    void apply(int u, int v, PathComposite::L act) {
        tree.apply(u, v, act);
        for (int x : path(u, v)) values[x] = act.mul * values[x] + act.add;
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

    void check_root(int root, int u, int v) {
        auto a = path(root, u), b = path(root, v);
        assert(!a.empty() && !b.empty());
        assert(tree.get_root(u) == root);
        assert(tree.parent(u) == (a.size() > 1 ? a[a.size() - 2] : -1));
        size_t i = 1;
        while (i < min(a.size(), b.size()) && a[i] == b[i]) ++i;
        assert(tree.lca(u, v) == a[i - 1]);
    }

    void check_all() {
        for (int u = 0; u < (int)values.size(); ++u) {
            auto actual = tree.get(u);
            assert(actual == PathComposite::T(2, values[u]));
            int root = tree.get_root(u);
            assert(tree.connected(u, root));
            for (int v = 0; v < (int)values.size(); ++v) {
                auto vertices = path(u, v);
                assert(tree.connected(u, v) == !vertices.empty());
                if (!vertices.empty()) {
                    assert(tree.dist(u, v) == (int)vertices.size() - 1);
                    assert(tree.jump(u, v, -1) == -1);
                    assert(tree.jump(u, v, (int)vertices.size()) == -1);
                    for (int k = 0; k < (int)vertices.size(); ++k)
                        assert(tree.jump(u, v, k) == vertices[k]);
                    check_fold(vertices);
                } else {
                    assert(tree.lca(u, v) == -1);
                    assert(tree.jump(u, v, 0) == -1);
                }
            }
        }
    }
};

int main() {
    LazyLinkCutTree<PathComposite> from_vec(vector<PathComposite::T>{{2, 10}, {2, 20}, {2, 30}});
    bool first = from_vec.link(0, 1), second = from_vec.link(1, 2);
    assert(first && second);
    from_vec.evert(0);
    assert(from_vec.get_root(2) == 0 && from_vec.parent(0) == -1 && from_vec.parent(1) == 0 && from_vec.parent(2) == 1);
    assert(from_vec.lca(1, 2) == 1 && from_vec.lca(2, 0) == 0);
    assert(from_vec.dist(0, 2) == 2 && from_vec.jump(0, 2, 1) == 1);
    from_vec.apply(0, 2, {3, 1});
    assert(from_vec.get(0).second == 31 && from_vec.get(1).second == 61 && from_vec.get(2).second == 91);

    ForestCheck empty(0);
    empty.check_all();
    ForestCheck one(1);
    one.apply(0, 0, {0, UINT64_MAX});
    one.tree.evert(0);
    one.link(0, 0);
    one.cut(0, 0);
    one.check_all();

    ForestCheck branch(4);
    branch.link(1, 2);
    branch.link(0, 1);
    branch.link(3, 2);
    for (int i = 0; i < 4; ++i) branch.set(i, i + 1);
    int first_dist = branch.tree.dist(2, 0);
    int second_dist = branch.tree.dist(2, 3);
    auto end = branch.tree.get(3);
    assert(first_dist == 2 && second_dist == 1 && end.second == 4);
    branch.check_fold({3, 2, 1});
    branch.apply(1, 3, {3, 2});
    branch.check_fold({0, 1, 2, 3});
    branch.check_all();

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

    ForestCheck deep(65);
    for (int v = 1; v <= 64; ++v) {
        deep.link(v - 1, v);
        deep.set(v, UINT64_MAX - v);
    }
    deep.apply(0, 64, {3, UINT64_MAX});
    deep.apply(64, 0, {UINT64_MAX, 7});
    deep.tree.evert(33);
    deep.apply(63, 1, {0, 11});
    deep.apply(2, 62, {5, 13});
    deep.set(31, 1ULL << 63);
    deep.check_fold(deep.path(64, 0));
    deep.cut(1, 63);
    deep.link(0, 64);
    deep.cut(33, 32);
    deep.cut(0, 64);
    deep.apply(64, 33, {7, 9});
    deep.apply(0, 32, {3, 5});
    deep.link(17, 48);
    deep.apply(64, 0, {UINT64_MAX, 1});
    deep.cut(17, 48);
    deep.link(64, 0);
    deep.check_all();

    mt19937 rng(545);
    for (int n : {16, 17, 31, 32, 33, 64, 129}) {
        ForestCheck f(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        for (int i = 1; i < n; ++i) {
            f.link(order[i - 1], order[i]);
            f.set(order[i], rng());
        }
        auto copy = f;
        copy.check_root(order.back(), order[0], order[n / 2]);
        f.link(order[3], order[1]);
        copy = f;
        copy.check_root(order[3], order[n - 1], order[5]);
        copy.cut(order[2], order[5]);
        copy.check_root(order[2], order.front(), order.back());
        for (int i = 0; i < 800; ++i) {
            int u = i < 20 ? order.front() : order[rng() % n];
            int v = i < 20 ? order.back() : order[rng() % n];
            if (i % 3) f.apply(u, v, {rng() % 6, rng()});
            else f.check_fold(f.path(u, v));
            if (i % 47 == 0) f.check_root(u, order[rng() % n], order[rng() % n]);
            if (i % 71 == 0) {
                int j = 1 + rng() % (n - 1);
                int x = order[j - 1], y = order[j];
                f.cut(x, y);
                f.check_root(x, order.front(), x);
                f.check_root(y, order.back(), y);
                reverse(order.begin() + j, order.end());
                f.link(x, order[j]);
                f.check_root(y, order.front(), x);
            }
        }
        f.check_fold(f.path(order.front(), order.back()));
    }

    {
        constexpr int n = 50003;
        vector<int> edges(n - 1);
        iota(edges.begin(), edges.end(), 0);
        shuffle(edges.begin(), edges.end(), rng);
        vector<uint64_t> a(n);
        LazyLinkCutTree<PathComposite> line(n, {3, 0});
        for (int i : edges) {
            bool linked = line.link(i + 1, i);
            assert(linked);
        }
        for (int i = 0; i < 96; ++i) {
            int l = i == 0 ? 0 : rng() % n, r = i == 0 ? n - 1 : rng() % n;
            if (l > r) swap(l, r);
            PathComposite::L act{rng(), rng()};
            line.apply(l, r, act);
            for (int j = l; j <= r; ++j) a[j] = a[j] * act.mul + 2 * act.add;
            int u = i % 2 ? 0 : n - 1, v = n - 1 - u;
            uint64_t scale = 1, total = 0;
            for (int j = 0; j < n; ++j) {
                scale *= 3;
                total = 3 * total + a[i % 2 ? j : n - 1 - j];
            }
            auto result = line.fold(u, v);
            assert(result == make_pair(scale, total));
        }
        for (int j = 0; j < n; ++j) {
            auto value = line.get(j);
            assert(value == PathComposite::T(3, a[j]));
        }
    }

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
                assert(value == PathComposite::T(2, forest.values[v]));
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
                if (!vertices.empty()) {
                    forest.apply(u, v, {rng() % 4, rng()});
                    if (!(step % 17)) forest.check_root(u, v, vertices[rng() % vertices.size()]);
                }
            }
        }
        forest.check_all();
    }
}
