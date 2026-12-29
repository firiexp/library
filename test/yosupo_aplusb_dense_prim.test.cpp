#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/spanning_tree/dense_prim.cpp"

template<class T>
inline void check(const vector<vector<T>> &a, optional<decay_t<T>> absent = nullopt) {
    int n = a.size();
    vector<KruskalEdge<T>> edges;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            if (!absent || a[i][j] != *absent) edges.emplace_back(i, j, a[i][j]);
        }
    }
    auto expected = kruskal(n, std::move(edges));
    auto verify = [&](const PrimResult<T> &result) {
        assert(result.exists == expected.exists && result.cost == expected.cost);
        if (!result.exists) {
            assert(result.edges.empty());
            return;
        }
        UnionFind uf(n);
        T cost(0);
        for (auto [u, v] : result.edges) {
            assert(0 <= u && u < n && 0 <= v && v < n);
            assert(!absent || a[u][v] != *absent);
            auto merged = uf.unite(u, v);
            assert(merged);
            cost += a[u][v];
        }
        assert(uf.count() <= 1 && cost == result.cost);
    };
    verify(dense_prim(a, absent));
    vector<vector<bool>> seen(n, vector<bool>(n));
    auto weight = [&](int u, int v) -> const T& {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        assert(!seen[u][v]);
        seen[u][v] = seen[v][u] = true;
        return a[u][v];
    };
    verify(dense_prim(n, weight, absent));
}

int main() {
    check<int>({});
    check<int>({{0}});
    check<int>({{0, -1}, {-1, 0}});
    check<int>({{0, -1}, {-1, 0}}, -1);
    check<long long>({{0, LLONG_MAX}, {LLONG_MAX, 0}});
    check<long long>({{0, LLONG_MIN}, {LLONG_MIN, 0}}, 0);
    check<double>({{0, 1.25, 0.5}, {1.25, 0, -0.25}, {0.5, -0.25, 0}});
    mt19937 rng(43);
    for (int n : {2, 3, 7, 15, 31, 32, 33, 63, 64, 65, 100, 256}) {
        for (int density : {0, 1, 5, 20, 33, 50, 99, 100}) {
            for (int trial = 0; trial < 4; ++trial) {
                vector<vector<int>> a(n, vector<int>(n, 1000));
                for (int i = 1; i < n; ++i) {
                    for (int j = 0; j < i; ++j) {
                        if (((trial & 1) && i == j + 1) || int(rng() % 100) < density) {
                            int w = trial < 2 ? 0 : int(rng() % 201) - 100;
                            a[i][j] = a[j][i] = w;
                        }
                    }
                }
                check(a, 1000);
            }
        }
    }
}
