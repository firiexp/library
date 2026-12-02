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
