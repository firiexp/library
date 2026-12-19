#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/directed/incremental_scc.cpp"

vector<int> brute(int n, const vector<pair<int, int>> &edges) {
    int m = edges.size();
    vector<int> answer(m, -1);
    for (int t = 0; t <= m; ++t) {
        vector<vector<bool>> reach(n, vector<bool>(n));
        for (int v = 0; v < n; ++v) reach[v][v] = true;
        for (int i = 0; i < t; ++i) reach[edges[i].first][edges[i].second] = true;
        for (int k = 0; k < n; ++k)
            for (int a = 0; a < n; ++a)
                for (int b = 0; b < n; ++b)
                    reach[a][b] = reach[a][b] || (reach[a][k] && reach[k][b]);
        for (int i = 0; i < m; ++i) {
            auto [a, b] = edges[i];
            if (answer[i] == -1 && reach[a][b] && reach[b][a]) answer[i] = t;
        }
    }
    return answer;
}

int main() {
    assert(incremental_scc(0, {}).empty());
    vector<pair<int, int>> edges = {{0, 1}, {1, 0}, {0, 1}, {2, 2}, {2, 3},
                                    {3, 4}, {4, 2}, {1, 2}, {0, 0}};
    vector<int> expected = {2, 2, 2, 0, 7, 7, 7, -1, 0};
    assert(incremental_scc(6, edges) == expected);
    assert(brute(6, edges) == expected);
    for (int m = 0, limit = 1; m <= 4; ++m, limit *= 9) {
        for (int code = 0; code < limit; ++code) {
            edges.clear();
            int x = code;
            for (int i = 0; i < m; ++i, x /= 9) edges.emplace_back(x % 3, x / 3 % 3);
            assert(incremental_scc(3, edges) == brute(3, edges));
        }
    }

    edges = {{0, 1}, {2, 3}, {3, 2}, {1, 2}, {1, 0}, {0, 2}, {2, 2}, {0, 1}, {0, 3}};
    expected = {5, 3, 3, -1, 5, -1, 0, 5, -1};
    assert(incremental_scc(100000, edges) == expected);
    assert(brute(4, edges) == expected);

    edges.clear();
    int n = 4097;
    for (int i = 1; i < n; ++i) edges.emplace_back(i - 1, i);
    for (int i = 1; i < n; ++i) edges.emplace_back(i, i - 1);
    for (int i = 1; i < n; ++i) edges.emplace_back(0, i);
    auto time = incremental_scc(n, edges);
    for (int i = 0; i < 3 * (n - 1); ++i) assert(time[i] == n + i % (n - 1));

    mt19937 rng(557);
    for (int trial = 0; trial < 1000; ++trial) {
        int n = 1 + rng() % 8, m = rng() % 25;
        edges.clear();
        for (int i = 0; i < m; ++i) {
            int from = rng() % n, to = rng() % n;
            edges.emplace_back(from, to);
        }
        assert(incremental_scc(n, edges) == brute(n, edges));
    }
}
