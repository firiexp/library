#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/matching/bipartite_edge_coloring.cpp"

void check(int l, int r, const vector<pair<int, int>> &edges) {
    auto [count, colors] = bipartite_edge_coloring(l, r, edges);
    assert(colors.size() == edges.size());
    vector<vector<int>> incident(l + r);
    for (int i = 0; i < int(edges.size()); ++i) {
        auto [u, v] = edges[i];
        assert(0 <= colors[i] && colors[i] < count);
        incident[u].push_back(colors[i]);
        incident[l + v].push_back(colors[i]);
    }
    int delta = 0;
    for (auto &at_vertex : incident) {
        delta = max(delta, int(at_vertex.size()));
        sort(at_vertex.begin(), at_vertex.end());
        assert(adjacent_find(at_vertex.begin(), at_vertex.end()) == at_vertex.end());
    }
    assert(count == delta);
}

int main() {
    check(0, 0, {});
    check(0, 5, {});
    check(7, 0, {});
    check(8, 9, {});
    check(6, 7, {{1, 5}, {4, 0}, {1, 5}, {3, 2}, {1, 6}, {4, 0}, {3, 3}});
    for (int mask = 0; mask < 729; ++mask) {
        vector<pair<int, int>> edges;
        int digits = mask;
        for (int u = 0; u < 2; ++u) {
            for (int v = 0; v < 3; ++v) {
                for (int i = 0; i < digits % 3; ++i) edges.emplace_back(u, v);
                digits /= 3;
            }
        }
        check(2, 3, edges);
    }

    mt19937 rng(555);
    for (int d : {1, 2, 3, 7, 8, 9, 15, 16, 17, 31, 32, 33}) {
        vector<pair<int, int>> edges;
        vector<int> perm(97);
        iota(perm.begin(), perm.end(), 0);
        for (int i = 0; i < d; ++i) {
            shuffle(perm.begin(), perm.end(), rng);
            for (int u = 0; u < int(perm.size()); ++u) edges.emplace_back(u, perm[u]);
        }
        shuffle(edges.begin(), edges.end(), rng);
        check(97, 97, edges);
    }
    for (int n : {2, 3, 4, 5, 9, 12}) {
        int limit = n * n * n;
        for (int d : {limit - 1, limit, limit + 1}) {
            vector<pair<int, int>> edges;
            vector<int> perm(n);
            iota(perm.begin(), perm.end(), 0);
            for (int i = 0; i < d; ++i) {
                if (i % 3 != 0) shuffle(perm.begin(), perm.end(), rng);
                for (int u = 0; u < n; ++u) edges.emplace_back(u, perm[u]);
            }
            shuffle(edges.begin(), edges.end(), rng);
            check(n, n, edges);
            edges.resize(edges.size() * 4 / 5);
            check(n, n + 2, edges);
        }
    }
    for (int tc = 0; tc < 500; ++tc) {
        int l = 1 + rng() % 25, r = 1 + rng() % 25;
        vector<pair<int, int>> edges(rng() % 100);
        for (auto &[u, v] : edges) {
            u = rng() % l;
            v = rng() % r;
        }
        check(l, r, edges);
    }

    vector<pair<int, int>> stars;
    for (int i = 1; i <= 20001; ++i) {
        stars.emplace_back(0, i);
        stars.emplace_back(i, 0);
    }
    check(40000, 50000, stars);
    check(1, 1, vector<pair<int, int>>(20001, {0, 0}));
}
