#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../tree/centroid/range_contour_add.cpp"

inline void check(const vector<vector<int>> &g, mt19937 &rng) {
    int n = g.size();
    vector<vector<int>> distance(n, vector<int>(n, -1));
    for (int v = 0; v < n; ++v) {
        queue<int> q;
        distance[v][v] = 0;
        q.push(v);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int w : g[u]) {
                if (distance[v][w] != -1) continue;
                distance[v][w] = distance[v][u] + 1;
                q.push(w);
            }
        }
    }
    vector<long long> values(n);
    for (auto &x : values) x = int(rng() % 101) - 50;
    vector<pair<int, int>> edges;
    for (int u = 0; u < n; ++u) for (int v : g[u]) {
        if (u < v) edges.emplace_back(u, v);
    }
    for (auto &[u, v] : edges) if (rng() & 1) swap(u, v);
    shuffle(edges.begin(), edges.end(), rng);
    RangeContourAdd contour(vector<vector<int>>(g), values);
    RangeContourAdd from_edges(edges, values, rng() % n);
    for (int u = 0; u < n; ++u) {
        assert(contour.get(u) == values[u]);
        assert(from_edges.get(u) == values[u]);
    }
    auto update = [&](int v, int l, int r, long long x) {
        contour.add(v, l, r, x);
        from_edges.add(v, l, r, x);
        for (int u = 0; u < n; ++u) {
            if (l <= distance[v][u] && distance[v][u] < r) values[u] += x;
            assert(contour.get(u) == values[u]);
            assert(from_edges.get(u) == values[u]);
        }
    };
    for (int v = 0; v < n; ++v) {
        update(v, INT_MIN, INT_MAX, 10000000000LL);
        update(v, INT_MIN, 0, 10);
        update(v, 1, 1, 5);
        update(v, 2, 1, 5);
        update(v, n, INT_MAX, 5);
        int radius = *max_element(distance[v].begin(), distance[v].end());
        for (int d = 0; d <= radius; ++d) update(v, d, d + 1, -3);
    }
    for (int step = 0; step < 100; ++step) {
        int l = int(rng() % (n + 5)) - 2;
        int r = int(rng() % (n + 5)) - 2;
        update(rng() % n, l, r, int(rng() % 201) - 100);
    }
}

int main() {
    RangeContourAdd empty(vector<vector<int>>{}, {});
    RangeContourAdd empty_edges(vector<pair<int, int>>{}, {});
    vector<pair<int, int>> arms{{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {1, 6}, {6, 7},
                                {7, 8}, {8, 9}, {9, 10}, {0, 11}};
    for (int i = 12; i < 21; ++i) arms.emplace_back(11, i);
    RangeContourSum sum(arms, vector<long long>(21, 1));
    RangeContourAdd add(arms, vector<long long>(21, 1));
    assert(sum.query(5, 0, 9) == 20 && sum.query(5, 9, 10) == 1);
    add.add(5, 9, 10, 42);
    add.add(5, 0, 9, -1);
    assert(add.get(10) == 43 && add.get(9) == 0);
    mt19937 rng(547);
    for (int n : {1, 2, 7, 16, 31, 64, 127, 129}) {
        vector<vector<int>> path(n), star(n), binary(n);
        for (int i = 1; i < n; ++i) {
            path[i - 1].push_back(i);
            path[i].push_back(i - 1);
            star[0].push_back(i);
            star[i].push_back(0);
            binary[(i - 1) / 2].push_back(i);
            binary[i].push_back((i - 1) / 2);
        }
        check(path, rng);
        check(star, rng);
        check(binary, rng);
    }
    for (int n : {65, 99, 130}) {
        vector<vector<int>> g(n);
        for (int i = 1; i < n; ++i) {
            int p = i <= n / 2 ? i - 1 : i - n / 2;
            g[i].push_back(p);
            g[p].push_back(i);
        }
        check(g, rng);
    }
    for (int arity : {2, 3, 4, 16}) {
        vector<vector<int>> g(97);
        for (int i = 1; i < (int)g.size(); ++i) {
            int p = (i - 1) / arity;
            g[p].push_back(i);
            g[i].push_back(p);
        }
        check(g, rng);
    }
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % 40;
        vector<vector<int>> g(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        for (int i = 1; i < n; ++i) {
            int p = order[rng() % i], v = order[i];
            g[p].push_back(v);
            g[v].push_back(p);
        }
        check(g, rng);
    }
    RangeContourAdd extremes(vector<vector<int>>{{1}, {0, 2}, {1}}, {0, 0, 0}, 2);
    extremes.add(0, 0, 2, LLONG_MIN);
    extremes.add(2, 0, 2, LLONG_MAX);
    assert(extremes.get(0) == LLONG_MIN);
    assert(extremes.get(1) == -1);
    assert(extremes.get(2) == LLONG_MAX);
    extremes.add(1, 0, 1, LLONG_MAX);
    assert(extremes.get(1) == LLONG_MAX - 1);
    vector<pair<int, int>> edges{{1, 0}, {2, 0}, {0, 3}, {3, 4}, {2, 5}, {1, 6}};
    RangeContourAdd high(edges, vector<long long>(7, LLONG_MAX), 4);
    high.add(0, INT_MIN, 2, LLONG_MIN);
    high.add(4, 1, 4, -3);
    high.add(5, 2, 3, 1);
    assert(high.get(0) == -3);
    for (int v : {1, 2, 3}) assert(high.get(v) == -4);
    for (int v : {4, 5, 6}) assert(high.get(v) == LLONG_MAX);
}
