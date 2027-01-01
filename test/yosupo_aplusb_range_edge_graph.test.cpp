#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 4;
#include "../util/basic/fastio.cpp"
#include "../graph/basic/range_edge_graph.cpp"
#include "../graph/shortest_path/dijkstra.cpp"

inline void check_cover() {
    for (int n : {1, 2, 3, 17, 63, 64, 65, 255, 257, 1000}) {
        RangeEdgeGraph<int> rg(n);
        auto edges = [&] {
            size_t count = 0;
            for (const auto& a : rg.graph()) count += a.size();
            return count;
        };
        size_t before = edges();
        assert(before == 4 * size_t(n - 1));
        rg.add_to_range(0, 0, n, 7);
        rg.add_from_range(0, n, 0, 8);
        rg.add_range_to_range(0, n, 0, n, 9);
        assert(edges() == before + 4);
        auto d = dijkstra(0, rg.graph());
        for (int v = 1; v < n; ++v) assert(d[v] == 7);
        d = dijkstra(n - 1, rg.graph());
        if (n > 1) assert(d[0] == 8);
        for (int v = 1; v + 1 < n; ++v) assert(d[v] == 9);
    }
    for (int op = 0; op < 3; ++op) {
        RangeEdgeGraph<int> rg(17);
        rg.add_edge(0, 0, 37);
        const auto& row = rg.graph()[0];
        while (row.size() < row.capacity()) rg.add_edge(0, 0, 37);
        const int& weight = row.back().cost;
        if (op == 0) rg.add_to_range(0, 1, 16, weight);
        if (op == 1) rg.add_range_to_range(0, 1, 1, 16, weight);
        if (op == 2) rg.add_from_range(0, 1, 1, weight);
        auto d = dijkstra(0, rg.graph());
        for (int v = 1; v <= (op == 2 ? 1 : 15); ++v) assert(d[v] == 37);
        assert(d[16] == INF<int>);
    }
}

int main() {
    check_cover();
    RangeEdgeGraph<int> empty(0);
    empty.add_range_to_range(0, 0, 0, 0, 0);
    assert(empty.graph().empty());
    RangeEdgeGraph<int> range(4);
    range.add_to_range(0, 1, 4, 7);
    auto result = dijkstra_restore(0, range.graph());
    auto path = result.path_to(3);
    assert(result.dist[3] == 7 && !path.empty() && path.front() == 0 && path.back() == 3);
    mt19937 rng(152);
    for (int tc = 0; tc < 4000; ++tc) {
        int n = 1 + rng() % 9;
        RangeEdgeGraph<long long> rg(n);
        vector<vector<long long>> expected(n, vector<long long>(n, INF<long long>));
        for (int i = 0; i < n; ++i) expected[i][i] = 0;
        for (int i = 0; i < 30; ++i) {
            int l1 = rng() % (n + 1), r1 = rng() % (n + 1);
            int l2 = rng() % (n + 1), r2 = rng() % (n + 1);
            if (l1 > r1) swap(l1, r1);
            if (l2 > r2) swap(l2, r2);
            int type = rng() % 4, u = rng() % n, v = rng() % n;
            long long w = rng() % 8;
            if (tc % 11 == 0) w *= 1000000000000LL;
            if (type == 0) {
                rg.add_edge(u, v, w);
                l1 = u; r1 = u + 1; l2 = v; r2 = v + 1;
            } else if (type == 1) {
                rg.add_to_range(u, l2, r2, w);
                l1 = u; r1 = u + 1;
            } else if (type == 2) {
                rg.add_from_range(l1, r1, v, w);
                l2 = v; r2 = v + 1;
            } else {
                size_t before = rg.graph().size();
                rg.add_range_to_range(l1, r1, l2, r2, w);
                assert(rg.graph().size() == before + (l1 < r1 && l2 < r2));
            }
            for (int a = l1; a < r1; ++a) {
                for (int b = l2; b < r2; ++b) expected[a][b] = min(expected[a][b], w);
            }
        }
        for (int k = 0; k < n; ++k) {
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    expected[i][j] = min(expected[i][j], expected[i][k] + expected[k][j]);
                }
            }
        }
        for (int i = 0; i < (int)rg.graph().size(); ++i) {
            for (const auto &e : rg.graph()[i]) assert(e.from == i);
        }
        for (int s = 0; s < n; ++s) {
            auto dist = dijkstra(s, rg.graph());
            for (int v = 0; v < n; ++v) assert(dist[v] == expected[s][v]);
        }
    }
    int n = 100000, q = 100000;
    RangeEdgeGraph<int> rg(n);
    rg.add_to_range(0, 0, n, 1);
    for (int i = 0; i < q; ++i) {
        int l = rng() % n, r = l + 1 + rng() % (n - l);
        int w = 1 + i % 11;
        if (i % 4 == 0) rg.add_range_to_range(0, n, l, r, w);
        if (i % 4 == 1) rg.add_range_to_range(l, r, n / 3, 2 * n / 3, w);
        if (i % 4 == 2) rg.add_to_range(i % n, l, l + 1, w);
        if (i % 4 == 3) rg.add_from_range(l, r, i % n, w);
    }
    auto dist = dijkstra(0, rg.graph());
    assert(dist[0] == 0);
    for (int v = 1; v < n; ++v) assert(dist[v] == 1);
    assert((int)rg.graph().size() == 3 * n - 2 + q / 2);
}
