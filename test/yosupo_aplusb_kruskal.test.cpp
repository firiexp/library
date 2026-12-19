#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/spanning_tree/kruskal.cpp"

template<class T>
void check(int n, vector<KruskalEdge<T>> edges) {
    auto got = kruskal(n, edges);
    for (int i = 0; i < (int)edges.size(); ++i) {
        if (edges[i].idx == -1) edges[i].idx = i;
    }
    sort(edges.begin(), edges.end(), [](const auto &a, const auto &b) {
        return tie(a.cost, a.idx) < tie(b.cost, b.idx);
    });
    UnionFind uf(n);
    vector<int> ids;
    T cost = 0;
    for (const auto &e : edges) {
        if (!uf.unite(e.from, e.to)) continue;
        cost += e.cost;
        ids.push_back(e.idx);
    }
    if (uf.count() > 1) {
        assert(!got.exists && got.cost == 0 && got.edge_id.empty());
    } else {
        assert(got.exists && got.cost == cost && got.edge_id == ids);
    }
}

int main() {
    check<int>(0, {});
    check<int>(1, {});
    mt19937 rng(17);
    for (int m : {13, 1023, 1024, 1025, 4096, 40000}) {
        for (int mode = 0; mode < 14; ++mode) {
            int n = 301;
            vector<KruskalEdge<long long>> edges;
            for (int i = 0; i < m; ++i) {
                int k = n - (mode == 12);
                int u = rng() % k, v = rng() % k;
                int id = mode < 6 ? -1 : (int)(rng() % 9999) - 500;
                long long w = (int)rng();
                if (mode == 0) w = i;
                if (mode == 1) w = -i;
                if (mode == 2) {
                    w = i == 0 ? LLONG_MAX : i;
                    if (!i) v = u;
                }
                if (mode == 3 || mode == 6) w = 7;
                if (mode == 4 || mode == 7) w %= 7;
                if (mode == 5 || mode == 8) w *= 1LL << 19;
                if (mode == 9) id = m - i;
                if (mode == 10) id = i / 2;
                if (mode == 11) id = i == 0 ? INT_MAX : INT_MIN + i;
                if (mode == 13) {
                    w = i % 2 ? -1 : 1;
                    id = i % 5;
                }
                edges.emplace_back(u, v, w, id);
            }
            if (mode >= 4) {
                edges.emplace_back(0, 0, LLONG_MIN, INT_MIN);
                edges.emplace_back(0, 0, LLONG_MAX, INT_MAX);
            }
            check(n, edges);
        }
    }
    vector<KruskalEdge<unsigned long long>> wide;
    vector<KruskalEdge<int>> small;
    vector<KruskalEdge<double>> real;
    for (int i = 0; i < 5000; ++i) {
        int u = rng() % 100, v = rng() % 100;
        int x = int(rng() % 2049) - 1024;
        wide.emplace_back(u, v, (1ULL << 56) + x);
        small.emplace_back(u, v, x);
        real.emplace_back(u, v, x * 0.5);
    }
    wide.emplace_back(0, 0, ULLONG_MAX);
    small.emplace_back(0, 0, INT_MIN);
    small.emplace_back(0, 0, INT_MAX);
    check(100, wide);
    check(100, small);
    check(100, real);
}
