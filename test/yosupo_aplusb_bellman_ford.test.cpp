#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;

#include "../graph/shortest_path/bellman_ford.cpp"

void check(int n, const vector<edge<ll>> &edges) {
    constexpr ll unreachable = 1000000000;
    vector<vector<ll>> d(n, vector<ll>(n, unreachable));
    for (int v = 0; v < n; ++v) d[v][v] = 0;
    for (const auto &e : edges) d[e.from][e.to] = min(d[e.from][e.to], e.cost);
    for (int k = 0; k < n; ++k) for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v)
        if (d[u][k] != unreachable && d[k][v] != unreachable)
            d[u][v] = min(d[u][v], d[u][k] + d[k][v]);
    for (int s = 0; s < n; ++s) {
        auto result = bellman_ford(s, n, edges);
        auto marked = bellman_ford_negative_loop(s, n, edges);
        bool any_negative = false;
        for (int v = 0; v < n; ++v) {
            bool negative = false;
            for (int k = 0; k < n; ++k)
                negative |= d[s][k] != unreachable && d[k][k] < 0 && d[k][v] != unreachable;
            any_negative |= negative;
            ll expected = negative ? -INF<ll> : d[s][v] == unreachable ? INF<ll> : d[s][v];
            assert(marked[v] == expected);
            if (!result.empty() && !negative)
                assert(result[v] == expected);
        }
        assert(result.empty() == any_negative);
    }
}

void self_check() {
    vector<edge<int>> loop{{0, 1, 0}, {1, 1, -800000000}};
    assert(bellman_ford(0, 3, loop).empty());
    assert((bellman_ford_negative_loop(0, 3, loop) == vector<int>{0, -INF<int>, INF<int>}));
    assert(bellman_ford_negative_cycle(0, 3, loop) == vector<int>{1});
    vector<edge<ll>> large{{0, 1, 0}, {1, 1, LLONG_MIN}, {2, 3, 7}, {1, 2, 5}, {4, 4, LLONG_MIN}};
    assert(bellman_ford(0, 5, large).empty());
    assert((bellman_ford_negative_loop(0, 5, large) == vector<ll>{0, -INF<ll>, -INF<ll>, -INF<ll>, INF<ll>}));
    assert(bellman_ford_negative_cycle(0, 5, large) == vector<int>{1});
    vector<ll> expected{INF<ll>, INF<ll>, 0, 7, INF<ll>};
    assert(bellman_ford(2, 5, large) == expected);
    assert(bellman_ford_negative_loop(2, 5, large) == expected);
    assert(bellman_ford_negative_cycle(2, 5, large).empty());
    for (int w : {400000000, INF<int> - 600000000, 600000000}) {
        int cost = 600000000 + w;
        vector<edge<int>> edges{
            {3, 4, 0}, {2, 3, -7}, {1, 2, w}, {0, 1, 600000000}, {5, 5, -1}
        };
        vector<int> expected{0, 600000000, cost, cost - 7, cost - 7, INF<int>};
        assert(bellman_ford_negative_loop(0, 6, edges) == expected);
        assert(bellman_ford(0, 6, edges) == expected);
        assert(bellman_ford_negative_cycle(0, 6, edges).empty());
        edges.emplace_back(2, 2, -1);
        assert(bellman_ford(0, 6, edges).empty());
        assert(bellman_ford_negative_cycle(0, 6, edges) == vector<int>{5});
        expected[2] = expected[3] = expected[4] = -INF<int>;
        assert(bellman_ford_negative_loop(0, 6, edges) == expected);
    }
    check(1, {});
    check(1, {{0, 0, -1}});
    check(1, {{0, 0, 1}});
    check(4, {{0, 1, -2}, {0, 1, 3}, {2, 3, -1}, {3, 2, 0}});
    check(7, {{5, 6, 1}, {4, 5, 1}, {3, 4, 1}, {2, 3, 1},
              {2, 2, -1}, {1, 2, 1}, {0, 1, 1}, {0, 6, 20}});
    check(8, {{0, 1, 3}, {1, 2, 2}, {3, 4, -2}, {4, 3, 1},
              {4, 5, 1}, {6, 3, 0}, {6, 7, 2}});
    vector<edge<ll>> path;
    for (int v = 63; v > 0; --v) path.emplace_back(v - 1, v, 1);
    check(64, path);
    path.emplace_back(32, 32, -1);
    check(64, path);
    vector<edge<ll>> sparse{{4999, 4999, -1}};
    vector<ll> distances(5000, INF<ll>);
    for (int v = 350; v > 0; --v) sparse.emplace_back(v - 1, v, -1);
    for (int v = 0; v <= 350; ++v) distances[v] = -v;
    assert(bellman_ford(0, 5000, sparse) == distances);
    assert(bellman_ford_negative_loop(0, 5000, sparse) == distances);
    sparse.emplace_back(340, 280, 59);
    fill(distances.begin() + 280, distances.begin() + 351, -INF<ll>);
    assert(bellman_ford(0, 5000, sparse).empty());
    assert(bellman_ford_negative_loop(0, 5000, sparse) == distances);
    mt19937 rng(62);
    for (int tc = 0; tc < 1200; ++tc) {
        int n = 1 + rng() % 8;
        vector<edge<ll>> edges;
        for (int i = rng() % (n * n + 1); i--; ) {
            int u = rng() % n, v = rng() % n;
            if (tc % 3 == 0 && u >= v) continue;
            edges.emplace_back(u, v, int(rng() % 15) - 5);
        }
        check(n, edges);
    }
}

int main() {
    self_check();
}
