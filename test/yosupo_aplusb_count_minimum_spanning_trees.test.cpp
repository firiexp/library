#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
constexpr int MOD = 3;
#include "../graph/spanning_tree/count_minimum_spanning_trees.cpp"

using Edge = KruskalEdge<int>;

void check(int n, const vector<Edge> &edges) {
    int best = INT_MAX, count = 0;
    for (int mask = 0; mask < (1 << edges.size()); ++mask) {
        if (__builtin_popcount(unsigned(mask)) != n - 1) continue;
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
    for (int tc = 0; tc < 10000; ++tc) {
        int n = 1 + rng() % 7, m = rng() % 13;
        vector<Edge> edges;
        for (int i = 0; i < m; ++i)
            edges.emplace_back(rng() % n, rng() % n, int(rng() % 5) - 2, i);
        check(n, edges);
    }
}
