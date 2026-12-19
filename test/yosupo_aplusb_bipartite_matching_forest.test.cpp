#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/matching/bipartite_matching_forest.cpp"

void check(int l, int r, const vector<pair<int, int>>& edges) {
    auto match = bipartite_matching_forest(l, r, edges);
    assert(int(match.size()) == l);
    HopcroftKarp hk(l, r);
    vector<bool> valid(l), used(r);
    for (auto [a, b] : edges) {
        hk.add_edge(a, b);
        if (match[a] == b) valid[a] = true;
    }
    int size = 0;
    for (int i = 0; i < l; ++i) {
        if (match[i] == -1) continue;
        assert(valid[i] && !used[match[i]]);
        used[match[i]] = true;
        ++size;
    }
    int expected = hk.max_matching();
    assert(size == expected);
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
    for (int t = 0; t < 2000; ++t) {
        int l = 1 + rng() % 80, r = 1 + rng() % 80, m = rng() % 400;
        vector<pair<int, int>> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % l, rng() % r);
        check(l, r, edges);
    }
}
