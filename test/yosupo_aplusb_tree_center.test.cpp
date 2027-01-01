#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/structure/tree_center.cpp"

inline void check(const vector<vector<int>> &g) {
    auto original = g;
    auto [radius, centers] = tree_center(g);
    assert(g == original);
    int n = g.size();
    if (n == 0) {
        assert(radius == 0 && centers.empty());
        return;
    }
    vector<vector<int>> dist(n, vector<int>(n, -1));
    vector<int> eccentricity(n);
    for (int s = 0; s < n; ++s) {
        queue<int> q;
        dist[s][s] = 0;
        q.push(s);
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int to : g[v]) if (dist[s][to] == -1) {
                dist[s][to] = dist[s][v] + 1;
                q.push(to);
            }
        }
        eccentricity[s] = *max_element(dist[s].begin(), dist[s].end());
    }
    int expected_radius = *min_element(eccentricity.begin(), eccentricity.end());
    vector<int> expected;
    for (int v = 0; v < n; ++v) if (eccentricity[v] == expected_radius) expected.push_back(v);
    sort(expected.begin(), expected.end(), [&](int u, int v) { return dist[0][u] > dist[0][v]; });
    assert(radius == expected_radius && centers == expected);
}

inline void check_all(int n) {
    int count = 1;
    for (int i = 2; i < n; ++i) count *= n;
    for (int code = 0; code < count; ++code) {
        vector<int> degree(n, 1), seq(n - 2);
        int x = code;
        for (int& v : seq) {
            v = x % n;
            ++degree[v];
            x /= n;
        }
        vector<vector<int>> g(n);
        auto connect = [&](int v, int u) {
            g[v].push_back(u);
            g[u].push_back(v);
            --degree[v];
            --degree[u];
        };
        for (int v : seq) connect(find(degree.begin(), degree.end(), 1) - degree.begin(), v);
        int v = find(degree.begin(), degree.end(), 1) - degree.begin();
        int u = find(degree.begin() + v + 1, degree.end(), 1) - degree.begin();
        connect(v, u);
        check(g);
    }
}

int main() {
    for (int n = 2; n <= 7; ++n) check_all(n);
    for (int n : {200000, 200001}) {
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            g[v].push_back(v - 1);
            g[v - 1].push_back(v);
        }
        auto [radius, centers] = tree_center(g);
        assert(radius == n / 2);
        vector<int> expected{n / 2};
        if (n % 2 == 0) expected.push_back(n / 2 - 1);
        assert(centers == expected);
    }
    mt19937 rng(183);
    for (int n = 0; n <= 80; ++n) {
        vector<int> labels(n);
        iota(labels.begin(), labels.end(), 0);
        for (int shape = 0; shape < 13; ++shape) {
            shuffle(labels.begin(), labels.end(), rng);
            vector<vector<int>> g(n);
            for (int v = 1; v < n; ++v) {
                int p = shape == 0 ? v - 1 : shape == 1 ? 0 : shape == 2 ? (v - 1) / 2 : rng() % v;
                g[labels[v]].push_back(labels[p]);
                g[labels[p]].push_back(labels[v]);
            }
            check(g);
            auto expected = tree_center(g);
            for (auto &adj : g) shuffle(adj.begin(), adj.end(), rng);
            assert(tree_center(g) == expected);
        }
    }
}
