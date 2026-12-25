#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/spanning_tree/kruskal.cpp"
#include "../graph/spanning_tree/mst_sensitivity.cpp"

void check(int n, vector<KruskalEdge<long long>> edges) {
    int m = (int)edges.size();
    for (int i = 0; i < m; ++i) edges[i].idx = i % 3 == 0 ? -1 : 1000 - i % 3;
    auto original = edges;
    auto result = mst_sensitivity(n, edges);
    optional<long long> best;
    vector<optional<long long>> forced(m), forbidden(m);
    auto minimize = [](optional<long long> &a, long long b) {
        if (!a || b < *a) a = b;
    };
    for (int mask = 0; mask < (1 << m); ++mask) {
        if (__builtin_popcount((unsigned)mask) != n - 1) continue;
        vector<int> component(n);
        iota(component.begin(), component.end(), 0);
        bool valid = true;
        long long cost = 0;
        for (int i = 0; i < m; ++i) {
            if (!((mask >> i) & 1)) continue;
            const auto &e = edges[i];
            int a = component[e.from], b = component[e.to];
            if (a == b) { valid = false; break; }
            for (int &c : component) if (c == b) c = a;
            cost += e.cost;
        }
        if (!valid) continue;
        minimize(best, cost);
        for (int i = 0; i < m; ++i) minimize((mask >> i) & 1 ? forced[i] : forbidden[i], cost);
    }
    assert(result.exists == best.has_value());
    assert(result.cost == best.value_or(0));
    assert(result.forced == forced && result.forbidden == forbidden);
    for (int i = 0; i < m; ++i) {
        const auto &a = edges[i], &b = original[i];
        assert(tie(a.from, a.to, a.cost, a.idx) == tie(b.from, b.to, b.cost, b.idx));
    }
}

int main() {
    check(1, {});
    long long large = 1000000000000LL;
    check(1, {{0, 0, -large}, {0, 0, large}});
    check(2, {{0, 1, -large}, {0, 1, -large + 1}});
    check(2, {{0, 1, large - 1}, {0, 1, large}});
    check(2, {{0, 1, LLONG_MIN}, {1, 0, LLONG_MAX}});
    check(2, {{0, 1, LLONG_MIN}, {1, 0, LLONG_MIN}});
    check(2, {{0, 1, LLONG_MAX}, {1, 0, LLONG_MAX}});
    check(3, {{0, 1, -large + 10}, {1, 2, large - 5}, {0, 2, 0}});
    check(3, {{2, 0, 4}, {0, 2, -2}, {1, 2, -2}, {0, 1, -2}, {1, 1, -100}, {0, 2, -2}});
    check(5, {{0, 1, -3}, {1, 2, -3}, {2, 0, -3}, {3, 4, 2}, {0, 0, -100}});
    vector<KruskalEdge<long long>> equal_edges;
    for (int u = 0; u < 5; ++u)
        for (int v = u + 1; v < 5; ++v) equal_edges.emplace_back(u, v, -7);
    check(5, equal_edges);
    reverse(equal_edges.begin(), equal_edges.end());
    check(5, equal_edges);
    for (int n = 1; n <= 4; ++n) {
        vector<pair<int, int>> pairs;
        for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) pairs.emplace_back(u, v);
        int combinations = 1 << (2 * pairs.size());
        for (int state = 0; state < combinations; ++state) {
            int code = state;
            vector<KruskalEdge<long long>> edges;
            for (auto [u, v] : pairs) {
                int choice = code % 4;
                code /= 4;
                if (choice) edges.emplace_back(u, v, choice - 2);
            }
            check(n, edges);
        }
    }
    mt19937 rng(139);
    for (int tc = 0; tc < 5000; ++tc) {
        int n = 1 + rng() % 8, m = rng() % 13;
        vector<KruskalEdge<long long>> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % n, rng() % n, (int)(rng() % 21) - 10);
        check(n, edges);
    }
    for (int m : {1023, 1024, 1025, 4097}) {
        int n = 57;
        vector<KruskalEdge<long long>> edges;
        for (int v = 1; v < n; ++v) edges.emplace_back(rng() % v, v, 0);
        while ((int)edges.size() < m) {
            long long w = ((long long)(rng() % 19) - 9) * (1LL << 32) + rng() % 7;
            edges.emplace_back(rng() % n, rng() % n, w, -17);
        }
        auto res = mst_sensitivity(n, edges);
        auto base = kruskal(n, edges);
        assert(res.exists && res.cost == base.cost);
        for (int i = 0; i < m; i += 13) {
            auto e = edges[i];
            auto rest = edges;
            rest.erase(rest.begin() + i);
            auto without = kruskal(n, rest);
            assert(without.exists == res.forbidden[i].has_value());
            if (without.exists) assert(*res.forbidden[i] == without.cost);
            if (e.from == e.to) {
                assert(!res.forced[i]);
            } else {
                for (auto &a : rest) {
                    if (a.from == e.to) a.from = e.from;
                    if (a.to == e.to) a.to = e.from;
                    if (a.from == n - 1) a.from = e.to;
                    if (a.to == n - 1) a.to = e.to;
                }
                auto contracted = kruskal(n - 1, rest);
                assert(contracted.exists && res.forced[i] == e.cost + contracted.cost);
            }
        }
    }
    int n = 100000;
    for (bool star : {false, true}) {
        vector<KruskalEdge<long long>> edges;
        for (int v = 1; v < n; ++v) edges.emplace_back(star ? 0 : v - 1, v, 1);
        auto bridges = mst_sensitivity(n, edges);
        assert(bridges.exists && bridges.cost == n - 1);
        for (int i = 0; i < n - 1; ++i) {
            assert(bridges.forced[i] == n - 1 && !bridges.forbidden[i]);
        }
        if (star) {
            for (int v = 1; v < n; ++v) edges.emplace_back(v, v == n - 1 ? 1 : v + 1, 2);
        } else {
            for (int v = 2; v < n; ++v) edges.emplace_back(0, v, 2);
        }
        auto result = mst_sensitivity(n, edges);
        assert(result.exists && result.cost == n - 1);
        for (int i = 0; i < (int)edges.size(); ++i) {
            assert(result.forced[i] == (i < n - 1 ? n - 1 : n));
            assert(result.forbidden[i] == (i < n - 1 ? n : n - 1));
        }
    }
}
