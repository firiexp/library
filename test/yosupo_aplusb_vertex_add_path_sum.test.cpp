#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular/modint_base.cpp"
#include "../tree/path/vertex_add_path_sum.cpp"

template<class T>
void check(int n, int shape, mt19937 &rng) {
    vector<int> id(n), parent(n);
    iota(id.begin(), id.end(), 0);
    shuffle(id.begin(), id.end(), rng);
    vector<pair<int, int>> edges;
    for (int v = 1; v < n; ++v) {
        parent[v] = shape == 0 ? v - 1 : shape == 1 ? 0 : int(rng() % v);
        edges.emplace_back(id[v], id[parent[v]]);
        if (rng() & 1) swap(edges.back().first, edges.back().second);
    }
    shuffle(edges.begin(), edges.end(), rng);
    vector<T> values(n);
    for (auto &x : values) x = int(rng() % 201) - 100;
    VertexAddPathSum tree(edges, values, shape == 0 ? id[0] : id[rng() % n]);
    for (int q = 0; q < 500; ++q) {
        int u = rng() % n, v = rng() % n;
        if (q % 3 == 0) {
            T x = int(rng() % 201) - 100;
            tree.add(id[u], x);
            values[id[u]] += x;
        }
        T actual = tree.query(id[u], id[v]);
        T expected = 0;
        while (u != v) {
            if (u < v) swap(u, v);
            expected += values[id[u]];
            u = parent[u];
        }
        assert(actual == expected + values[id[u]]);
    }
}

int main() {
    mt19937 rng(7382);
    for (int n : {1, 2, 3, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        for (int shape = 0; shape < 15; ++shape) {
            check<ll>(n, shape, rng);
            check<modint<998244353>>(n, shape, rng);
        }
    }
    VertexAddPathSum<ll> tree({{0, 1}, {0, 2}}, {LLONG_MIN, LLONG_MAX, 1});
    assert(tree.query(1, 2) == 0);
    tree.add(2, -1);
    assert(tree.query(2, 1) == -1);
    assert(tree.query(0, 2) == LLONG_MIN);
}
