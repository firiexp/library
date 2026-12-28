#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/subgraph/count_c4.cpp"

inline long long brute_force(int n, const vector<pair<int, int>> &edges) {
    vector<vector<bool>> adj(n, vector<bool>(n));
    for (auto [u, v] : edges) adj[u][v] = adj[v][u] = true;
    long long total = 0;
    for (int a = 0; a < n; ++a) {
        for (int b = a + 1; b < n; ++b) {
            for (int c = b + 1; c < n; ++c) {
                for (int d = c + 1; d < n; ++d) {
                    total += adj[a][b] && adj[b][c] && adj[c][d] && adj[d][a];
                    total += adj[a][b] && adj[b][d] && adj[d][c] && adj[c][a];
                    total += adj[a][c] && adj[c][b] && adj[b][d] && adj[d][a];
                }
            }
        }
    }
    return total;
}

inline void check_per_edge(int n, const vector<pair<int, int>>& edges) {
    vector<vector<int>> mult(n, vector<int>(n));
    for (auto [u, v] : edges) {
        ++mult[u][v];
        ++mult[v][u];
    }
    auto counts = count_c4_per_edge(n, edges);
    assert(counts.size() == edges.size());
    for (int i = 0; i < (int)edges.size(); ++i) {
        auto [u, v] = edges[i];
        long long expected = 0;
        for (int a = 0; a < n; ++a) {
            if (a == u || a == v) continue;
            for (int b = 0; b < n; ++b) {
                if (b == u || b == v || b == a) continue;
                expected += 1LL * mult[u][a] * mult[a][b] * mult[b][v];
            }
        }
        assert(counts[i] == expected);
    }
}

inline void check_blocks() {
    mt19937 rng(6919);
    for (int n : {63, 64, 65, 127, 128, 129, 257}) {
        vector<pair<int, int>> edges;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < i; ++j) edges.emplace_back(i, j);
        shuffle(edges.begin(), edges.end(), rng);
        long long per = (n - 2) * (n - 3);
        assert(count_c4(n, edges) == n * (n - 1) * per / 8);
        for (int copies : {1, 3, 4}) {
            auto multi = edges;
            for (int k = 1; k < copies; ++k)
                for (auto [u, v] : edges) multi.emplace_back(v, u);
            auto ans = count_c4_per_edge(n, multi);
            assert(ans.size() == multi.size());
            for (auto v : ans) assert(v == per * copies * copies * copies);
        }
    }
    vector<pair<int, int>> edges;
    for (int u = 0; u < 65; ++u) {
        for (int v = 0; v < u; ++v) {
            int copies = rng() % 8;
            for (int j = 0; j < copies; ++j) edges.emplace_back(u, v);
        }
    }
    shuffle(edges.begin(), edges.end(), rng);
    check_per_edge(65, edges);
    check_per_edge(110, edges);
}

int main() {
    check_blocks();
    for (int n = 0; n <= 6; ++n) {
        vector<pair<int, int>> all;
        for (int u = 0; u < n; ++u)
            for (int v = 0; v < u; ++v) all.emplace_back(u, v);
        for (int mask = 0; mask < (1 << all.size()); ++mask) {
            vector<pair<int, int>> edges;
            for (int i = 0; i < (int)all.size(); ++i)
                if (mask >> i & 1) edges.push_back(all[i]);
            assert(count_c4(n, edges) == brute_force(n, edges));
            check_per_edge(n, edges);
        }
    }
    mt19937 rng(558);
    for (int trial = 0; trial < 1000; ++trial) {
        int n = rng() % 15, density = rng() % 101;
        vector<pair<int, int>> edges;
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < u; ++v) {
                if ((int)(rng() % 100) < density) edges.emplace_back(u, v);
            }
        }
        shuffle(edges.begin(), edges.end(), rng);
        for (auto &[u, v] : edges) if (rng() & 1) swap(u, v);
        assert(count_c4(n, edges) == brute_force(n, edges));
        int m = edges.size();
        for (int i = 0; i < m; ++i) {
            int copies = rng() % 4;
            while (copies--) edges.emplace_back(edges[i].second, edges[i].first);
        }
        shuffle(edges.begin(), edges.end(), rng);
        check_per_edge(n, edges);
    }
    int leaves = 100000;
    vector<pair<int, int>> bipartite;
    for (int i = 0; i < leaves; ++i) {
        bipartite.emplace_back(0, i + 2);
        bipartite.emplace_back(1, i + 2);
    }
    assert(count_c4(leaves + 2, bipartite) == 1LL * leaves * (leaves - 1) / 2);
    auto counts = count_c4_per_edge(leaves + 2, bipartite);
    for (long long count : counts) assert(count == leaves - 1);

    vector<pair<int, int>> cycle;
    for (int i = 0; i < 300000; ++i) cycle.emplace_back(i % 4, (i + 1) % 4);
    counts = count_c4_per_edge(4, cycle);
    for (long long count : counts) assert(count == 75000LL * 75000 * 75000);
}
