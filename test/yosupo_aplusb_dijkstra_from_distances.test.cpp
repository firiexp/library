#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../util/basic/fastio.cpp"
#include "../datastructure/heap/radixheap.cpp"
#include "../graph/shortest_path/dijkstra_radix_heap.cpp"
#include "../graph/shortest_path/dijkstra.cpp"
#include "../graph/shortest_path/dijkstra_radix_heap.cpp"

void check(const vector<ll>& initial, const vector<vector<edge<ll>>>& g) {
    int n = g.size();
    vector<vector<ll>> dist(n, vector<ll>(n, INF<ll>));
    for (int i = 0; i < n; ++i) {
        dist[i][i] = 0;
        for (auto e : g[i]) dist[i][e.to] = min(dist[i][e.to], e.cost);
    }
    for (int k = 0; k < n; ++k) for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
        if (dist[i][k] != INF<ll> && dist[k][j] != INF<ll>) {
            dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]);
        }
    }
    vector<ll> expected(n, INF<ll>);
    for (int v = 0; v < n; ++v) for (int s = 0; s < n; ++s) {
        if (initial[s] != INF<ll> && dist[s][v] != INF<ll>) {
            expected[v] = min(expected[v], initial[s] + dist[s][v]);
        }
    }
    auto original = initial;
    assert(dijkstra_from_distances(initial, g) == expected);
    assert(initial == original);
    auto moved = initial;
    auto storage = moved.data();
    auto result = dijkstra_from_distances(std::move(moved), g);
    assert(result == expected && result.data() == storage);
    if (n) {
        int s = n / 2;
        assert(dijkstra(s, g) == dist[s]);
        vector<edge<ll>> edges;
        for (int v = 0; v < n; ++v) for (auto e : g[v]) edges.emplace_back(v, e.to, e.cost);
        assert(dijkstra_restore(s, n, edges).dist == dist[s]);
        assert(dijkstra_radix_heap(s, g) == dist[s]);
    }
}

void self_check() {
    vector<vector<edge<int>>> integer_graph(4);
    integer_graph[0] = {{1, INF<int> - 2}, {2, 1}};
    integer_graph[2] = {{1, 0}, {0, 0}};
    assert((dijkstra_radix_heap(0, integer_graph) == vector<int>{0, 1, 1, INF<int>}));
    check({}, {});
    check({INF<ll>, INF<ll>}, {{{1, 0}}, {{0, 0}}});
    check({50, -10, INF<ll>}, {{{2, 1}}, {{0, 2}, {0, 3}}, {}});
    check({LLONG_MIN, INF<ll>}, {{{1, 7}}, {}});
    check({INF<ll> - 10, INF<ll>}, {{{1, 7}}, {}});
    vector<vector<edge<ll>>> limits = {{{1, LLONG_MAX}, {2, 3}}, {{3, 4}},
                                       {{3, LLONG_MAX}}, {{4, LLONG_MAX}}, {}};
    vector<ll> seeds = {LLONG_MIN, 2, INF<ll>, 7, INF<ll>};
    auto extreme = dijkstra_from_distances(seeds, limits);
    assert((extreme == vector<ll>{LLONG_MIN, -1, LLONG_MIN + 3, 2, INF<ll>}));
    vector<ll> expected = {0, INF<ll>, 3, INF<ll>, INF<ll>};
    assert(dijkstra(0, limits) == expected);
    assert(dijkstra_radix_heap(0, limits) == expected);
    using U = unsigned long long;
    vector<vector<edge<U>>> positive = {{{1, 2}, {2, 7}}, {{2, ULLONG_MAX}}, {}};
    assert((dijkstra(0, positive) == vector<U>{0, 2, 7}));
    vector<vector<edge<double>>> fractional = {{{1, 1.5}, {2, 2.5}}, {{2, 0.5}}, {}};
    assert((dijkstra(0, fractional) == vector<double>{0, 1.5, 2.0}));
    for (int n = 1; n <= 32; ++n) {
        vector<vector<edge<ll>>> g(n);
        for (int v = 1; v < n; ++v) {
            g[0].emplace_back(v, 1);
            g[v].emplace_back(v - 1, 0);
        }
        vector<ll> initial(n, 2);
        initial[0] = -1;
        check(initial, g);
    }
    mt19937 rng(157);
    for (int tc = 0; tc < 2000; ++tc) {
        int n = 1 + rng() % 22;
        vector<vector<edge<ll>>> g(n);
        int m = rng() % 100;
        for (int i = 0; i < m; ++i) {
            int u = rng() % n, v = rng() % n;
            g[u].emplace_back(v, rng() % 31);
        }
        vector<ll> initial(n, INF<ll>);
        for (auto& x : initial) if (rng() % 3) x = int(rng() % 201) - 100;
        check(initial, g);
    }
}

int main() {
    self_check();
}
