#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 4;

#include "../graph/shortest_path/dijkstra_to.cpp"

template<class T>
void check(int n, const vector<edge<T>> &edges, int s, int t) {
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

int main() {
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
