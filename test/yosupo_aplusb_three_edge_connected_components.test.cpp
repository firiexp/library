#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/connectivity/three_edge_connected_components.cpp"

void check(int n, const vector<pair<int, int>> &edges) {
    vector<int> expected(n, (1 << n) - 1);
    auto intersect_reachable = [&](int skip1, int skip2) {
        vector<int> reach(n);
        for (int i = 0; i < n; ++i) reach[i] = 1 << i;
        for (int e = 0; e < (int)edges.size(); ++e) {
            if (e == skip1 || e == skip2) continue;
            auto [u, v] = edges[e];
            reach[u] |= 1 << v;
            reach[v] |= 1 << u;
        }
        for (int k = 0; k < n; ++k) {
            for (int v = 0; v < n; ++v) {
                if (reach[v] >> k & 1) reach[v] |= reach[k];
            }
        }
        for (int v = 0; v < n; ++v) expected[v] &= reach[v];
    };
    intersect_reachable(-1, -1);
    for (int i = 0; i < (int)edges.size(); ++i) {
        intersect_reachable(i, -1);
        for (int j = 0; j < i; ++j) intersect_reachable(i, j);
    }

    auto [groups, id] = three_edge_connected_components(n, edges);
    assert((int)id.size() == n);
    int seen = 0;
    for (int c = 0; c < (int)groups.size(); ++c) {
        assert(!groups[c].empty());
        int mask = 0;
        for (int v : groups[c]) {
            assert(0 <= v && v < n && !(seen >> v & 1));
            assert(id[v] == c);
            seen |= 1 << v;
            mask |= 1 << v;
        }
        for (int v : groups[c]) assert(mask == expected[v]);
    }
    assert(seen == (1 << n) - 1);
}

int main() {
    check(0, {});
    check(8, {{0, 2}, {2, 1}, {0, 3}, {3, 1}, {0, 4}, {4, 1}, {5, 5}, {6, 6}});
    check(8, {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}, {3, 4}, {2, 5},
              {4, 5}, {4, 6}, {4, 7}, {5, 6}, {5, 7}, {6, 7}});

    for (int multiplicities = 0; multiplicities < (1 << 12); ++multiplicities) {
        vector<pair<int, int>> edges;
        int digits = multiplicities;
        for (int v = 1; v < 4; ++v) {
            for (int u = 0; u < v; ++u) {
                for (int i = 0; i < (digits & 3); ++i) edges.emplace_back(u, v);
                digits >>= 2;
            }
        }
        check(4, edges);
    }

    mt19937 rng(553);
    for (int trial = 0; trial < 2500; ++trial) {
        int n = 1 + rng() % 8;
        int m = rng() % 20;
        vector<pair<int, int>> edges(m);
        for (auto &[u, v] : edges) {
            u = rng() % n;
            v = rng() % n;
        }
        check(n, edges);
    }

    int n = 100000;
    vector<pair<int, int>> chain;
    for (int v = 1; v < n; ++v) {
        for (int i = 0; i < 1 + v % 3; ++i) chain.emplace_back(v - 1, v);
    }
    auto [groups, id] = three_edge_connected_components(n, chain);
    assert((int)groups.size() == n - n / 3);
    for (int v = 1; v < n; ++v) assert((id[v] == id[v - 1]) == (v % 3 == 2));
}
