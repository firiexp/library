#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../graph/shortest_path/k_shortest_walk.cpp"

vector<ll> naive(int s, int t, int k, const vector<vector<edge<ll>>> &g) {
    vector<int> count(g.size());
    vector<ll> result;
    priority_queue<pair<__int128, int>, vector<pair<__int128, int>>, greater<>> queue;
    queue.emplace(0, s);
    while (!queue.empty() && (int)result.size() < k) {
        auto [cost, v] = queue.top();
        queue.pop();
        if (cost > LLONG_MAX) break;
        if (count[v] == k) continue;
        ++count[v];
        if (v == t) result.push_back(cost);
        for (const auto &e : g[v]) {
            if (count[e.to] < k) queue.emplace(cost + e.cost, e.to);
        }
    }
    return result;
}

void check(const vector<vector<edge<ll>>> &g, int s, int t, int k) {
    auto copy = g;
    auto expected = naive(s, t, k, g);
    assert(k_shortest_walk(s, t, k, g) == expected);
    assert(k_shortest_walk_reachable(s, t, k, g) == expected);
    for (int v = 0; v < (int)g.size(); ++v) {
        assert(copy[v].size() == g[v].size());
        for (int i = 0; i < (int)g[v].size(); ++i) {
            assert(copy[v][i].from == g[v][i].from);
            assert(copy[v][i].to == g[v][i].to);
            assert(copy[v][i].cost == g[v][i].cost);
        }
    }
}

void self_check() {
    vector<vector<edge<ll>>> empty(1);
    assert(k_shortest_walk(0, 0, 0, empty).empty());
    assert(k_shortest_walk(0, 0, 1, empty) == vector<ll>{0});
    assert(k_shortest_walk(0, 0, 10, empty) == vector<ll>{0});
    vector<vector<edge<ll>>> return_to_target(3);
    return_to_target[0].emplace_back(1, 2);
    return_to_target[0].emplace_back(1, 2);
    return_to_target[1].emplace_back(2, 3);
    return_to_target[2].emplace_back(1, 4);
    assert(k_shortest_walk(0, 1, 7, return_to_target) == vector<ll>({2, 2, 9, 9, 16, 16, 23}));
    vector<vector<edge<ll>>> tied(2);
    tied[0].emplace_back(1, 0);
    tied[0].emplace_back(1, 0);
    tied[1].emplace_back(0, 0);
    tied[1].emplace_back(1, 0);
    assert(k_shortest_walk(0, 1, 10000, tied) == vector<ll>(10000, 0));
    for (int mask = 0; mask < 81; ++mask) {
        vector<vector<edge<ll>>> g(2);
        int state = mask;
        for (int u = 0; u < 2; ++u) for (int v = 0; v < 2; ++v) {
            int kind = state % 3;
            state /= 3;
            if (kind) g[u].emplace_back(u, v, kind == 1 ? 0 : 3);
        }
        for (int s = 0; s < 2; ++s) for (int t = 0; t < 2; ++t) check(g, s, t, 8);
    }
    vector<vector<edge<ll>>> g(4);
    g[0].emplace_back(1, 0);
    g[0].emplace_back(1, 0);
    g[1].emplace_back(0, 0);
    g[1].emplace_back(2, 5);
    g[2].emplace_back(1, 0);
    g[3].emplace_back(3, 0);
    g[3].emplace_back(1, 4);
    for (int s = 0; s < 4; ++s) for (int t = 0; t < 4; ++t) {
        check(g, s, t, 0);
        check(g, s, t, 1);
        check(g, s, t, 30);
    }
    vector<vector<edge<ll>>> large_cost(3);
    large_cost[0].emplace_back(1, 3000000000LL);
    large_cost[0].emplace_back(1, 3000000000LL);
    large_cost[1].emplace_back(2, 4000000000LL);
    check(large_cost, 0, 2, 10);
    large_cost[0].clear();
    large_cost[1].clear();
    large_cost[0].emplace_back(2, LLONG_MAX);
    large_cost[0].emplace_back(2, LLONG_MAX - 1);
    check(large_cost, 0, 2, 5);
    vector<vector<edge<ll>>> loops(1);
    loops[0].emplace_back(0, LLONG_MAX - 1);
    loops[0].emplace_back(0, LLONG_MAX);
    check(loops, 0, 0, 3);
    check(loops, 0, 0, 6);
    for (int degree : {3, 128}) {
        vector<vector<edge<ll>>> graph(5);
        graph[0].emplace_back(1, LLONG_MAX - 2);
        graph[1].emplace_back(3, 1);
        graph[1].emplace_back(3, 2);
        graph[1].emplace_back(3, 2);
        graph[1].emplace_back(3, 3);
        graph[2].emplace_back(3, LLONG_MAX);
        for (int i = 0; i < degree; ++i) graph[0].emplace_back(2, i);
        check(graph, 0, 3, 10);
        graph[0].clear();
        graph[0].emplace_back(2, 1);
        check(graph, 0, 3, 1);
    }
    mt19937 rng(84);
    for (int degree : {0, 1, 30, 31, 32, 33, 64, 126, 127, 128, 129, 257}) {
        for (int mode = 0; mode < 4; ++mode) {
            vector<vector<edge<ll>>> graph(6);
            for (int v = 0; v < 4; ++v) graph[v].emplace_back(v + 1, 1);
            for (int i = 0; i < degree; ++i) {
                int to = mode == 0 ? 4 : mode == 1 ? 5 : rng() % 5;
                graph[2].emplace_back(to, mode == 2 ? 0 : rng() % 9);
            }
            if (mode == 3) graph[4].emplace_back(2, 0);
            for (int k : {0, 1, 2, 100}) check(graph, 0, 4, k);
        }
    }
    for (int tc = 0; tc < 10000; ++tc) {
        int n = 1 + rng() % 8, m = rng() % 25;
        vector<vector<edge<ll>>> graph(n);
        for (int i = 0; i < m; ++i) graph[rng() % n].emplace_back(rng() % n, rng() % 10);
        check(graph, rng() % n, rng() % n, rng() % 25);
        if (tc < 1000) {
            for (auto &adj : graph) for (auto &e : adj)
                if (rng() % 2) e.cost = LLONG_MAX - e.cost;
            check(graph, rng() % n, rng() % n, 20);
        }
    }
    vector<vector<edge<int>>> path(20000);
    for (int i = 0; i < 19999; ++i) path[i].emplace_back(i + 1, 1);
    assert(k_shortest_walk(0, 19999, 20, path) == vector<int>{19999});
    path.back().emplace_back(19999, 7);
    auto costs = k_shortest_walk(0, 19999, 20, path);
    assert(costs.size() == 20);
    for (int i = 0; i < 20; ++i) assert(costs[i] == 19999 + 7 * i);
}

int main() {
    self_check();
}
