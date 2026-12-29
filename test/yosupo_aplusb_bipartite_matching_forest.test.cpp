#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/matching/bipartite_matching_forest.cpp"

inline void check(int l, int r, const vector<pair<int, int>>& edges) {
    auto match = bipartite_matching_forest(l, r, edges);
    assert(int(match.size()) == l);
    vector<vector<int>> adj(l);
    vector<bool> valid(l);
    vector<int> reverse(r, -1);
    for (auto [a, b] : edges) {
        adj[a].push_back(b);
        if (match[a] == b) valid[a] = true;
    }
    int size = 0;
    for (int i = 0; i < l; ++i) {
        if (match[i] == -1) continue;
        assert(valid[i] && reverse[match[i]] == -1);
        reverse[match[i]] = i;
        ++size;
    }
    vector<int> queue;
    vector<bool> seen(l), cover(r);
    for (int i = 0; i < l; ++i) {
        if (match[i] >= 0) continue;
        seen[i] = true;
        queue.push_back(i);
    }
    for (size_t i = 0; i < queue.size(); ++i) {
        for (int v : adj[queue[i]]) {
            cover[v] = true;
            int u = reverse[v];
            assert(u >= 0);
            if (seen[u]) continue;
            seen[u] = true;
            queue.push_back(u);
        }
    }
    assert(l - int(queue.size()) + count(cover.begin(), cover.end(), true) == size);
    for (auto [a, b] : edges) assert(!seen[a] || cover[b]);
}

int main() {
    check(0, 0, {});
    check(0, 5, {});
    check(6, 0, {});
    for (int mask = 0; mask < (1 << 16); ++mask) {
        vector<pair<int, int>> edges;
        for (int i = 0; i < 16; ++i) {
            if ((mask >> i) & 1) edges.emplace_back(i / 4, i % 4);
        }
        check(4, 4, edges);
    }
    for (int k : {7, 8, 64}) {
        vector<pair<int, int>> edges;
        for (int i = 0; i < k; ++i) {
            edges.emplace_back(i, i);
            edges.emplace_back(i, k + i);
            for (int j = 0; j < k; ++j) edges.emplace_back(k + i, j);
        }
        check(2 * k, 2 * k, edges);
    }
    mt19937 rng(63781);
    for (int m : {4095, 4096, 4097}) {
        vector<pair<int, int>> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % 1024, rng() % 1047);
        check(1024, 1047, edges);
        for (auto& e : edges) swap(e.first, e.second);
        check(1047, 1024, edges);
    }
    for (int t = 0; t < 2000; ++t) {
        int l = 1 + rng() % 80, r = 1 + rng() % 80, m = rng() % 400;
        vector<pair<int, int>> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % l, rng() % r);
        check(l, r, edges);
    }
}
