#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
inline constexpr int MOD = 3;
#include "../graph/spanning_tree/count_minimum_spanning_trees.cpp"

using Edge = KruskalEdge<int>;

inline void check(int n, const vector<Edge> &edges) {
    int best = INT_MAX, count = 0;
    for (int mask = 0; mask < (1 << edges.size()); ++mask) {
        if (int(bitset<32>(mask).count()) != n - 1) continue;
        UnionFind uf(n);
        int cost = 0;
        for (int i = 0; i < int(edges.size()); ++i) if (mask >> i & 1) {
            uf.unite(edges[i].from, edges[i].to);
            cost += edges[i].cost;
        }
        if (uf.count() != 1) continue;
        if (cost < best) {
            best = cost;
            count = 0;
        }
        if (cost == best) ++count;
    }
    assert(count_minimum_spanning_trees(n, edges) == mint(count));
}

int main() {
    check(1, {{0, 0, -2}});
    check(3, {{0, 1, 1}, {1, 2, 2}, {0, 2, 2}});
    check(3, {{0, 1, 0}, {1, 2, 0}, {2, 0, 0}});
    check(4, {{0, 1, 1}, {2, 3, 1}});
    check(4, {{0, 1, -1}, {1, 0, -1}, {2, 3, -1}, {2, 3, -1}, {0, 2, 0}, {1, 3, 0}});
    mt19937 rng(801);
    {
        int n = 50000;
        vector<KruskalEdge<long long>> edges;
        for (int v = 1; v < n; ++v) {
            edges.emplace_back(v, v - 1, LLONG_MIN);
            edges.emplace_back(v - 1, v, LLONG_MIN);
            edges.emplace_back(v, v, LLONG_MAX);
        }
        shuffle(edges.begin(), edges.end(), rng);
        assert(count_minimum_spanning_trees(n, edges) == mint(2).pow(n - 1));
        edges.emplace_back(n - 1, 0, LLONG_MIN);
        assert(count_minimum_spanning_trees(n, edges) == mint(n + 1) * mint(2).pow(n - 2));
    }
    {
        vector<KruskalEdge<unsigned long long>> edges;
        for (int v = 1; v < 2051; ++v) {
            ull cost = v % 3 ? ULLONG_MAX : 0;
            edges.emplace_back(v - 1, v, cost);
            edges.emplace_back(v, v - 1, cost);
        }
        shuffle(edges.begin(), edges.end(), rng);
        assert(count_minimum_spanning_trees(2051, edges) == mint(2).pow(2050));
    }
    {
        int k = 97;
        vector<Edge> edges{{0, 0, -1}, {0, k, 2}, {1, k + 1, 2}};
        for (int u = 1; u < k; ++u) {
            for (int v = 0; v < u; ++v) {
                edges.emplace_back(u, v, 1, v);
                edges.emplace_back(v + k, u + k, 1, u);
            }
        }
        shuffle(edges.begin(), edges.end(), rng);
        auto count = count_minimum_spanning_trees(2 * k, edges);
        assert(count == mint(k).pow(2 * (k - 2)) * 2);
    }
    for (int tc = 0; tc < 10000; ++tc) {
        int n = 1 + rng() % 7, m = rng() % 13;
        vector<Edge> edges;
        for (int i = 0; i < m; ++i)
            edges.emplace_back(rng() % n, rng() % n, int(rng() % 5) - 2, i);
        check(n, edges);
    }
}
