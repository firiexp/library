#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

#include "../math/modular/modint_base.cpp"
#include "../tree/path/vertex_add_path_sum.cpp"

template<class T>
inline void check(int n, int shape, mt19937 &rng, int order = 0) {
    vector<int> id(n), parent(n);
    iota(id.begin(), id.end(), 0);
    shuffle(id.begin(), id.end(), rng);
    vector<pair<int, int>> edges;
    for (int v = 1; v < n; ++v) {
        parent[v] = shape == 0 ? v - 1 : shape == 1 ? 0 : int(rng() % v);
        if (shape == 15) parent[v] = v == n - 1 ? 0 : v - 1;
        if (shape == 16) parent[v] = (v - 1) / 2;
        edges.emplace_back(id[v], id[parent[v]]);
        if (order == 1 || (!order && (rng() & 1))) swap(edges.back().first, edges.back().second);
    }
    if (!order) shuffle(edges.begin(), edges.end(), rng);
    vector<T> values(n);
    for (auto &x : values) x = int(rng() % 201) - 100;
    VertexAddPathSum tree(edges, values, shape == 0 ? id[0] : id[rng() % n]);
    for (int q = 0; q < (n > 4096 ? 60 : 500); ++q) {
        int u = rng() % n, v = rng() % n;
        if (q % 17 == 0) u = 0;
        if (q % 19 == 0) v = n - 1;
        if (q % 11 == 3) v = u;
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

template<class T>
inline void extreme() {
    T high = numeric_limits<T>::max(), low = numeric_limits<T>::lowest();
    VertexAddPathSum<T> line({{0, 1}, {1, 2}}, {high, 1, -1});
    assert(line.query(0, 2) == high && line.query(1, 2) == 0);
    VertexAddPathSum<T> star({{0, 1}, {0, 2}}, {low, -1, 1});
    assert(star.query(1, 2) == low && star.query(0, 2) == low + 1);
    vector<pair<int, int>> edges = {{0, 1}, {0, 2}, {2, 3}, {1, 4}, {3, 5}};
    VertexAddPathSum<T> tree(edges, {high, 1, -1, 0, -1, 1});
    assert(tree.query(4, 5) == high);
    tree.add(0, low);
    assert(tree.query(4, 5) == -1);
    tree.add(1, high);
    assert(tree.query(1, 2) == high - 1);
}

int main() {
    mt19937 rng(7382);
    for (int n : {1, 2, 3, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        for (int shape = 0; shape < 15; ++shape) {
            check<ll>(n, shape, rng);
            check<modint<998244353>>(n, shape, rng);
        }
    }
    for (int n : {15, 16, 17, 255, 256, 257, 4095, 4096, 4097, 65535, 65536, 65537}) {
        for (int shape : {0, 1, 2, 15, 16}) {
            for (int order = 0; order <= 2; ++order) {
                check<ll>(n, shape, rng, order);
                if (n <= 4097) check<modint<998244353>>(n, shape, rng, order);
            }
        }
    }
    extreme<signed char>();
    extreme<int>();
    extreme<long long>();
#if defined(__SIZEOF_INT128__)
    extreme<__int128_t>();
#endif
    VertexAddPathSum<ll> tree({{0, 1}, {0, 2}}, {LLONG_MIN, LLONG_MAX, 1});
    assert(tree.query(1, 2) == 0);
    tree.add(2, -1);
    assert(tree.query(2, 1) == -1);
    assert(tree.query(0, 2) == LLONG_MIN);
}
