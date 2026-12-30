#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 4;

#include "../graph/shortest_path/dijkstra_to.cpp"

template<class T>
inline void check(int n, const vector<edge<T>> &edges, int s, int t) {
    vector<T> dist(n, INF<T>);
    dist[s] = 0;
    for (int i = 1; i < n; ++i) {
        bool changed = false;
        for (const auto &e : edges) {
            if (e.cost >= INF<T> - dist[e.from]) continue;
            T next = dist[e.from] + e.cost;
            if (next < dist[e.to]) {
                dist[e.to] = next;
                changed = true;
            }
        }
        if (!changed) break;
    }
    auto [cost, path] = dijkstra_to(s, t, n, edges);
    assert(cost == dist[t]);
    if (cost == INF<T>) {
        assert(path.empty());
        return;
    }
    vector<bool> seen(n);
    int v = s;
    seen[s] = true;
    T sum = 0;
    for (int id : path) {
        assert(0 <= id && id < (int)edges.size());
        const auto &e = edges[id];
        assert(e.from == v && !seen[e.to]);
        assert(e.cost < INF<T> - sum);
        sum += e.cost;
        v = e.to;
        seen[v] = true;
    }
    assert(sum == cost && v == t);
}

template<class T>
inline void thresholds() {
    mt19937 rng(1541);
    for (int k : {1, 2, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 512}) {
        vector<edge<T>> edges;
        int hub = 513, end = hub + k + 1;
        for (int i = 0; i < hub; ++i) edges.emplace_back(i, i + 1, i % 3);
        for (int i = 1; i <= k; ++i) {
            edges.emplace_back(hub, hub + i, i);
            edges.emplace_back(hub + i, end, 2 * (k - i));
            edges.emplace_back(hub + i, hub, 0);
        }
        check(end + 1, edges, 0, end);
        edges.emplace_back(0, end, INF<T> - 1);
        edges.emplace_back(hub, end, numeric_limits<T>::max());
        edges.emplace_back(hub + k, end, 0);
        for (int i = 1; i <= k; ++i) edges.emplace_back(0, hub + i, INF<T> - k - 1 + i);
        shuffle(edges.begin(), edges.end(), rng);
        check(end + 1, edges, 0, end);
        check(end + 1, edges, end, 0);
        check(end + 1, edges, hub, hub - 1);
    }
    for (int k : {62, 63, 64, 65, 127, 128, 129}) {
        for (int shortcut : {0, 3, 1000}) {
            vector<edge<T>> edges = {{0, 1, 1}, {1, 2, 0}, {2, 3, 1}, {2, 10, T(shortcut)}};
            for (int i = 3; i < 10; ++i) {
                for (int d = k; d; --d) edges.emplace_back(i, i + 1, d);
                edges.emplace_back(i, i - 1, 0);
            }
            check(11, edges, 0, 10);
            check(11, edges, 3, 10);
            shuffle(edges.begin(), edges.end(), rng);
            check(11, edges, 0, 10);
        }
    }
}

int main() {
    for (int d : {0, 3, 4, 7, 9}) {
        vector<edge<int>> edges = {{0, 1, 1}, {1, 1, 0}, {1, 3, 2}, {2, 3, 0}, {3, 7, d},
                                   {3, 4, 1}, {4, 5, 2}, {5, 6, 1}, {6, 7, 1}, {6, 3, 0}};
        check(8, edges, 0, 7);
        reverse(edges.begin(), edges.end());
        check(8, edges, 0, 7);
    }
    thresholds<int>();
    thresholds<long long>();
    check<int>(5, {{0, 1, 0}, {1, 2, 0}, {2, 0, 0}, {3, 4, 0}}, 0, 4);
    check<int>(5, {{0, 1, 1}, {1, 1, 0}, {1, 2, 2}, {2, 4, 0}, {1, 4, 3}}, 0, 4);
    check<int>(1, {}, 0, 0);
    check<int>(3, {}, 0, 2);
    check<int>(4, {{0, 1, 8}, {0, 1, 2}, {1, 2, 0}, {2, 1, 0}, {1, 1, 0}}, 0, 2);
    check<int>(3, {{0, 1, INF<int> - 2}, {1, 2, INT_MAX}, {1, 2, 1}}, 0, 2);
    check<long long>(3, {{0, 1, INF<long long> - 1}, {1, 2, LLONG_MAX}}, 0, 2);
    vector<edge<long long>> wide;
    for (int i = 1; i <= 300; ++i) {
        wide.emplace_back(1, i + 1, i);
        wide.emplace_back(i + 1, 302, 1000 - 2 * i);
    }
    wide.emplace_back(0, 1, 1LL << 54);
    wide.emplace_back(0, 302, 1LL << 55);
    check(304, wide, 0, 302);
    check(304, wide, 0, 303);

    mt19937 rng(714);
    for (int trial = 0; trial < 1800; ++trial) {
        int n = 1 + rng() % (trial % 3 ? 30 : 230);
        int m = rng() % (n * 9);
        vector<edge<int>> edges;
        int bound = trial % 5 ? 10000 : 2;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % n, rng() % n, rng() % bound);
        int s = rng() % n, t = rng() % n;
        check(n, edges, s, t);
    }
}
