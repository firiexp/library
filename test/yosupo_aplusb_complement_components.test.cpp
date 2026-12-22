#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/connectivity/complement_components.cpp"

void check(const vector<vector<int>> &g) {
    int n = g.size();
    auto before = g;
    vector<vector<bool>> adjacent(n, vector<bool>(n));
    for (int v = 0; v < n; ++v) for (int u : g[v]) adjacent[v][u] = true;
    vector<int> expected(n, -1), actual(n, -1);
    int count = 0;
    for (int start = 0; start < n; ++start) if (expected[start] < 0) {
        queue<int> q;
        q.push(start);
        expected[start] = count++;
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int u = 0; u < n; ++u) {
                if (u == v || adjacent[v][u] || expected[u] >= 0) continue;
                expected[u] = expected[v];
                q.push(u);
            }
        }
    }
    auto validate = [&](const vector<vector<int>> &components) {
        fill(actual.begin(), actual.end(), -1);
        assert(int(components.size()) == count);
        for (int i = 0; i < int(components.size()); ++i) {
            assert(!components[i].empty());
            for (int v : components[i]) {
                assert(0 <= v && v < n);
                assert(actual[v] == -1);
                actual[v] = i;
            }
        }
        for (int v = 0; v < n; ++v) {
            assert(actual[v] >= 0);
            for (int u = 0; u < n; ++u)
                assert((actual[v] == actual[u]) == (expected[v] == expected[u]));
        }
    };
    validate(complement_components(g));
    assert(g == before);
    vector<pair<int, int>> edges;
    for (int v = 0; v < n; ++v) for (int u : g[v]) {
        if (v < u) edges.emplace_back(v, u);
    }
    reverse(edges.begin(), edges.end());
    for (size_t i = 0; i < edges.size(); i += 2) swap(edges[i].first, edges[i].second);
    auto saved = edges;
    validate(complement_components(n, edges));
    assert(edges == saved);
}

int main() {
    for (int n : {63, 64, 65, 127, 128, 129}) {
        vector<vector<int>> g(n);
        for (int v = 0; v < n; ++v) for (int u = 0; u < v; ++u) {
            if (v == u + 1 && v != 32) continue;
            g[u].push_back(v);
            g[v].push_back(u);
        }
        check(g);
    }
    for (int h : {63, 64, 65}) {
        vector<vector<int>> g(4 * h);
        for (int v = 0; v < h; ++v) for (int u = v + 1; u < 4 * h; ++u) {
            if ((u < h && u == v + 1) || (v == 0 && u == h)) continue;
            g[u].push_back(v);
            g[v].push_back(u);
        }
        check(g);
    }
    for (int cut : {1, 2, 23, 40, 78}) {
        for (int missing : {0, 1}) {
            vector<vector<int>> g(83);
            for (int v = 0; v < 83; ++v) for (int u = 0; u < v; ++u) {
                if (v < 79 && (u < cut) == (v < cut)) continue;
                if (missing && u == 0 && v == cut) continue;
                g[u].push_back(v);
                g[v].push_back(u);
            }
            check(g);
        }
    }
    {
        int n = 100000;
        vector<vector<int>> star(n);
        for (int v = 1; v < n; ++v) {
            star[0].push_back(v);
            star[v].push_back(0);
        }
        auto parts = complement_components(star);
        assert(parts.size() == 2);
        if (parts[0].size() > parts[1].size()) swap(parts[0], parts[1]);
        assert(parts[0] == vector<int>{0});
        assert(int(parts[1].size()) == n - 1);
        vector<pair<int, int>> edges;
        edges.reserve(n - 1);
        for (int v = 1; v < n; ++v) edges.emplace_back(0, v);
        auto groups = complement_components(n, edges);
        assert(groups.size() == 2);
        edges.pop_back();
        groups = complement_components(n, edges);
        assert(groups.size() == 1 && int(groups.front().size()) == n);
    }
    for (int n = 0; n <= 6; ++n) {
        int m = n * (n - 1) / 2;
        for (int mask = 0; mask < (1 << m); ++mask) {
            vector<vector<int>> g(n);
            int bit = 0;
            for (int v = 0; v < n; ++v) for (int u = 0; u < v; ++u, ++bit) {
                if (!(mask >> bit & 1)) continue;
                g[v].push_back(u);
                g[u].push_back(v);
            }
            check(g);
        }
    }
    mt19937 rng(41);
    for (int tc = 0; tc < 500; ++tc) {
        int n = rng() % 101, density = rng() % 101;
        vector<vector<int>> g(n);
        for (int v = 0; v < n; ++v) for (int u = 0; u < v; ++u) {
            if (int(rng() % 100) >= density) continue;
            g[v].push_back(u);
            g[u].push_back(v);
        }
        for (auto &adj : g) shuffle(adj.begin(), adj.end(), rng);
        check(g);
    }
}
