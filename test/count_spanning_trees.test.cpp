#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
constexpr int MOD = 998244353;
#include "../graph/spanning_tree/count_spanning_trees.cpp"
#include "../graph/spanning_tree/count_spanning_trees.cpp"

mint brute(int n, const vector<SpanningTreeEdge> &edges) {
    mint answer = 0;
    for (int mask = 0; mask < (1 << edges.size()); ++mask) {
        if (__builtin_popcount(unsigned(mask)) != n - 1) continue;
        vector<vector<int>> graph(n);
        mint weight = 1;
        for (int i = 0; i < int(edges.size()); ++i) if (mask >> i & 1) {
            auto [u, v, w] = edges[i];
            graph[u].push_back(v);
            graph[v].push_back(u);
            weight *= w;
        }
        vector<bool> seen(n);
        vector<int> queue{0};
        seen[0] = true;
        for (int i = 0; i < int(queue.size()); ++i) {
            for (int v : graph[queue[i]]) if (!seen[v]) {
                seen[v] = true;
                queue.push_back(v);
            }
        }
        if (int(queue.size()) == n) answer += weight;
    }
    return answer;
}

mint cofactor(int n, const vector<SpanningTreeEdge> &edges) {
    vector<vector<mint>> a(n - 1, vector<mint>(n - 1));
    for (auto [u, v, w] : edges) {
        if (u < n - 1) a[u][u] += w;
        if (v < n - 1) a[v][v] += w;
        if (u < n - 1 && v < n - 1) {
            a[u][v] -= w;
            a[v][u] -= w;
        }
    }
    return matrix_determinant(std::move(a));
}

void check_paths() {
    vector<SpanningTreeEdge> edges{{0, 2, -3}, {2, 1, 3}, {0, 3, 4}, {3, 1, 5}, {0, 1, 7}};
    assert(count_spanning_trees(4, edges) == mint(-81));
    edges[3].weight = -4;
    assert(count_spanning_trees(4, edges) == mint(0));
    edges[3].weight = 0;
    assert(count_spanning_trees(4, edges) == mint(-36));
    edges.push_back({2, 2, 10});
    edges.push_back({4, 5, 3});
    edges.push_back({4, 5, 2});
    assert(count_spanning_trees(6, edges) == mint(0));
    mt19937 rng(39376);
    for (int tc = 0; tc < 1200; ++tc) {
        int k = 1 + rng() % 10, n = k;
        edges.clear();
        int paths = rng() % 19;
        for (int i = 0; i < paths; ++i) {
            int u = rng() % k, v = rng() % k;
            int len = 1 + rng() % 7;
            for (int j = 1; j <= len; ++j) {
                int next = j == len ? v : n++;
                int w = tc % 3 == 0 ? (j % 2 ? 1 : -1) : int(rng() % 31) - 15;
                edges.push_back({u, next, w});
                u = next;
            }
        }
        for (int i = 0; i < tc % 9; ++i) {
            int u = rng() % n;
            edges.push_back({u, n++, 3});
        }
        shuffle(edges.begin(), edges.end(), rng);
        for (auto &e : edges) if (rng() & 1) swap(e.u, e.v);
        assert(count_spanning_trees(n, edges) == cofactor(n, edges));
    }
}

int main() {
    check_paths();
    assert(count_spanning_trees(1, {}) == mint(1));
    assert(count_spanning_trees(1, {{0, 0, 0}, {0, 0, -2}}) == mint(1));
    assert(count_spanning_trees(2, {}) == mint(0));
    assert(count_spanning_trees(2, {{0, 1, 3}, {1, 0, -3}}) == mint(0));
    assert(count_spanning_trees(3, {{0, 1}, {1, 2}, {2, 0}}) == mint(3));
    assert(count_spanning_trees(3, {{0, 1, 2}, {1, 2}, {2, 0}}) == mint(5));
    for (const auto &edges : vector<vector<SpanningTreeEdge>>{
             {{0, 1, 2}, {1, 2, 3}, {2, 0, -4}, {1, 3, 5}, {3, 4, -2}, {4, 1, 7}, {3, 1, -1}, {1, 1, 11}},
             {{0, 1, 2}, {1, 2, 3}, {2, 0, 4}, {1, 3, 5}, {3, 4, -2}, {4, 4, 7}},
             {{0, 1, 3}, {0, 1, -3}, {1, 2, 2}, {2, 3, 5}, {3, 4, 7}},
             {{0, 1, 2}, {1, 2, 0}, {2, 0, 3}, {1, 3, 0}, {3, 4, 5}},
             {{0, 1, 2}, {1, 2, 3}, {2, 0, 4}, {3, 4, 5}},
             {{0, 1, 2}, {1, 2, 3}, {3, 4, 5}}})
        assert(count_spanning_trees(5, edges) == brute(5, edges));
    {
        vector<SpanningTreeEdge> edges{{0, 1, 2}, {1, 0, 3}, {2, 3, 5}, {3, 4, -2}, {4, 2, 7}};
        assert(count_spanning_trees(5, edges) == brute(5, edges));
        edges.push_back({1, 2, 4});
        assert(count_spanning_trees(5, edges) == brute(5, edges));
        edges.back().weight = MOD;
        assert(count_spanning_trees(5, edges) == brute(5, edges));
        edges.back().weight = 4;
        edges[1].weight = -2;
        assert(count_spanning_trees(5, edges) == brute(5, edges));
    }
    {
        const int n = 200000;
        vector<SpanningTreeEdge> edges;
        for (int v = 1; v < n; ++v) edges.push_back({v - 1, v, 2});
        assert(count_spanning_trees(n, edges) == mint(2).pow(n - 1));
        edges.push_back({0, 2, 2});
        assert(count_spanning_trees(n, edges) == mint(3) * mint(2).pow(n - 1));
        edges.back() = {n - 1, 0, 2};
        assert(count_spanning_trees(n, edges) == mint(n) * mint(2).pow(n - 1));
        edges[0].weight = 0;
        assert(count_spanning_trees(n, edges) == mint(2).pow(n - 1));
        edges[n - 1].weight = 0;
        assert(count_spanning_trees(n, edges) == mint(0));
    }
    mt19937 rng(299);
    for (int trial = 0; trial < 3000; ++trial) {
        int n = 1 + rng() % 7, m = rng() % 13;
        vector<SpanningTreeEdge> edges;
        for (int i = 0; i < m; ++i)
            edges.push_back({int(rng() % n), int(rng() % n), int(rng() % 7) - 3});
        assert(count_spanning_trees(n, edges) == brute(n, edges));
        for (auto &edge : edges) edge.weight = 1;
        assert(count_spanning_trees(n, edges) == brute(n, edges));
    }
    for (int n = 2; n <= 25; ++n) {
        vector<SpanningTreeEdge> edges;
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v) edges.push_back({u, v});
        assert(count_spanning_trees(n, edges) == mint(n).pow(n - 2));
    }
}
