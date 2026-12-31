#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../util/offline/mo.cpp"
#include "../tree/path/tree_mo.cpp"

inline void check_steps() {
    const int n = 61;
    vector<vector<int>> g(n), dist(n, vector<int>(n, -1));
    mt19937 rng(311);
    for (int v = 1; v < n; ++v) {
        int u = rng() % v;
        g[v].push_back(u);
        g[u].push_back(v);
    }
    vector<pair<int, int>> paths;
    for (int s = 0; s < n; ++s) {
        vector<int> q{s};
        dist[s][s] = 0;
        for (int i = 0; i < n; ++i) {
            int v = q[i];
            for (int u : g[v]) if (dist[s][u] < 0) {
                dist[s][u] = dist[s][v] + 1;
                q.push_back(u);
                paths.emplace_back(u, s);
            }
        }
    }
    for (int root : {0, 13, n - 1}) {
        for (auto &row : g) shuffle(row.begin(), row.end(), rng);
        vector<int> order(n);
        int tick = 0;
        auto dfs = [&](auto &self, int v, int p) -> void {
            order[v] = tick++;
            for (int u : g[v]) if (u != p) self(self, u, v);
        };
        dfs(dfs, root, -1);
        int l = root, r = root, calls = 0, expected = 1;
        vector<char> active(n);
        vector<int> seen(paths.size());
        tree_mo_solve(g, paths,
            [&](int v) { assert(!active[v]); active[v] = 1; ++calls; },
            [&](int v) { assert(active[v]); active[v] = 0; ++calls; },
            [&](int id) {
                ++seen[id];
                auto [u, v] = paths[id];
                if (order[u] > order[v]) swap(u, v);
                expected += dist[l][u] + dist[r][v];
                assert(calls == expected);
                for (int i = 0; i < n; ++i) {
                    assert(active[i] == (dist[u][i] + dist[i][v] == dist[u][v]));
                }
                l = u;
                r = v;
            }, root);
        assert(calls == expected + dist[l][r] + 1);
        assert(count(seen.begin(), seen.end(), 1) == (int)paths.size());
        assert(count(active.begin(), active.end(), 1) == 0);
    }
}

inline void check_deep() {
    int n = 100000;
    vector<vector<int>> g(n * 2);
    for (int v = 0; v < n; ++v) {
        g[v].push_back(v + n);
        g[v + n].push_back(v);
        if (v) {
            g[v].push_back(v - 1);
            g[v - 1].push_back(v);
        }
    }
    vector<pair<int, int>> paths{{0, n - 1}, {2 * n - 1, n}, {n, 0}, {1, 1}, {n, n}};
    vector<int> expected{n, n + 2, 2, 1, 1};
    int count = 0, queries = 0;
    vector<char> active(n * 2);
    tree_mo_solve(g, paths,
        [&](int v) { assert(!active[v]); ++count; active[v] = 1; },
        [&](int v) { assert(active[v]); --count; active[v] = 0; },
        [&](int id) {
            assert(count == expected[id]);
            assert(active[paths[id].first] && active[paths[id].second]);
            ++queries;
        });
    assert(count == 0 && queries == (int)paths.size());
}

int main() {
    check_steps();
    check_deep();
    tree_mo_solve({}, {}, [](int) { assert(false); }, [](int) { assert(false); },
                  [](int) { assert(false); });
    mt19937 rng(153);
    for (int tc = 0; tc < 2000; ++tc) {
        int n = 1 + rng() % 35, q = rng() % 61;
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            int u = rng() % v;
            g[u].push_back(v);
            g[v].push_back(u);
        }
        vector<pair<int, int>> paths(q);
        vector<vector<char>> expected(q, vector<char>(n));
        vector<int> colors(n), distinct(q);
        for (int &c : colors) c = rng() % 8;
        for (int id = 0; id < q; ++id) {
            auto &[s, t] = paths[id];
            s = rng() % n; t = rng() % n;
            vector<int> parent(n, -1), queue{s};
            parent[s] = s;
            for (int i = 0; i < (int)queue.size(); ++i) {
                int v = queue[i];
                for (int u : g[v]) {
                    if (parent[u] == -1) parent[u] = v, queue.push_back(u);
                }
            }
            set<int> used;
            for (int v = t;; v = parent[v]) {
                expected[id][v] = 1;
                used.insert(colors[v]);
                if (v == s) break;
            }
            distinct[id] = (int)used.size();
        }
        auto original_g = g;
        auto original_paths = paths;
        for (int run = 0; run < 2; ++run) {
            vector<char> active(n);
            vector<int> seen(q), frequency(8);
            int current = 0;
            tree_mo_solve(g, paths,
                [&](int v) {
                    assert(!active[v]);
                    active[v] = 1;
                    if (frequency[colors[v]]++ == 0) ++current;
                },
                [&](int v) {
                    assert(active[v]);
                    active[v] = 0;
                    if (--frequency[colors[v]] == 0) --current;
                },
                [&](int id) {
                    assert(0 <= id && id < q);
                    assert(active == expected[id] && current == distinct[id]);
                    ++seen[id];
                }, rng() % n);
            assert(current == 0 && count(active.begin(), active.end(), 0) == n);
            assert(count(seen.begin(), seen.end(), 1) == q);
            assert(g == original_g && paths == original_paths);
        }
    }
    for (bool star : {false, true}) {
        int n = 200000, q = 100000;
        vector<vector<int>> g(n);
        for (int v = 1; v < n; ++v) {
            int u = star ? 0 : v - 1;
            g[u].push_back(v);
            g[v].push_back(u);
        }
        vector<pair<int, int>> paths(q);
        for (auto &[u, v] : paths) u = rng() % n, v = rng() % n;
        vector<char> active(n);
        long long sum = 0;
        int count = 0, answers = 0;
        tree_mo_solve(g, paths,
            [&](int v) { assert(!active[v]); active[v] = 1; sum += v; ++count; },
            [&](int v) { assert(active[v]); active[v] = 0; sum -= v; --count; },
            [&](int id) {
                ++answers;
                auto [u, v] = paths[id];
                if (u > v) swap(u, v);
                if (star) {
                    assert(sum == (u == v ? u : u + v));
                    assert(count == (u == v ? 1 : u == 0 ? 2 : 3));
                } else {
                    assert(sum == (long long)(u + v) * (v - u + 1) / 2);
                    assert(count == v - u + 1);
                }
            }, n - 1);
        assert(sum == 0 && count == 0 && answers == q);
    }
}
