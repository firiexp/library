#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/dynamic/offlinedynamicconnectivity.cpp"

void check(int n, const vector<vector<int>> &count, const UndoableUnionFind &uf) {
    vector<int> component(n, -1);
    for (int s = 0; s < n; ++s) {
        if (component[s] != -1) continue;
        vector<int> queue{s};
        component[s] = s;
        for (size_t i = 0; i < queue.size(); ++i) {
            int v = queue[i];
            for (int u = 0; u < n; ++u) {
                if (!(count[u][v] || count[v][u]) || component[u] != -1) continue;
                component[u] = s;
                queue.push_back(u);
            }
        }
    }
    assert(uf.count() == (int)set<int>(component.begin(), component.end()).size());
    for (int u = 0; u < n; ++u) {
        assert(uf.size(u) == std::count(component.begin(), component.end(), component[u]));
        for (int v = 0; v < n; ++v) assert(uf.same(u, v) == (component[u] == component[v]));
    }
}

int main() {
    UndoableUnionFind uf(4);
    uf.unite(0, 1);
    int saved = uf.snapshot();
    assert(saved == 1);
    auto merged = uf.unite(1, 0);
    assert(!merged && merged.keep == 0 && merged.absorbed == -1 && uf.get_state() == 2 && uf.count() == 3);
    int inner = uf.get_state();
    uf.unite(2, 3);
    uf.rollback(inner);
    uf.rollback();
    assert(uf.get_state() == 1 && uf.count() == 3 && uf.size(1) == 2);
    uf.undo();
    uf.rollback();
    assert(uf.get_state() == 0 && uf.count() == 4);
    uf.unite(1, 2);
    uf.unite(1, 3);
    uf.rollback(-1);
    assert(uf.get_state() == 1 && uf.same(1, 2) && !uf.same(1, 3));
    mt19937 rng(192);
    for (int trial = 0; trial < 400; ++trial) {
        int n = 2 + rng() % 12, q = trial < 10 ? trial : rng() % 150;
        OfflineDynamicConnectivity dc(n, q);
        vector<vector<int>> count(n, vector<int>(n));
        vector<vector<int>> start(n, vector<int>(n));
        vector<vector<vector<int>>> states;
        vector<vector<pair<int, int>>> expected(2 * dc.sz);
        auto add = [&](int l, int r, pair<int, int> e) {
            for (int left = l, right = r; left < right; ) {
                int width = 1;
                while (left % (2 * width) == 0 && left + 2 * width <= right) width *= 2;
                expected[(dc.sz + left) / width].push_back(e);
                left += width;
            }
        };
        for (int t = 0; t < q; ++t) {
            for (int i = rng() % 5; i > 0; --i) {
                int u = rng() % n, v = rng() % n;
                if (u > v) swap(u, v);
                if (count[u][v] && rng() % 2) {
                    dc.erase(t, v, u);
                    if (--count[u][v] == 0) add(start[u][v], t, {u, v});
                } else {
                    dc.insert(t, u, v);
                    if (count[u][v]++ == 0) start[u][v] = t;
                }
            }
            states.push_back(count);
        }
        for (int u = 0; u < n; ++u) for (int v = u; v < n; ++v)
            if (count[u][v]) add(start[u][v], q, {u, v});
        for (int repeat = 0; repeat < 2; ++repeat) {
            dc.build();
            int time = 0;
            vector<int> stack;
            vector<bool> visited(2 * dc.sz);
            dc.dfs([&](int k, const auto &edges) {
                assert(!visited[k]);
                visited[k] = true;
                assert(edges.size() == expected[k].size());
                assert((vector<pair<int, int>>(edges.begin(), edges.end()) == expected[k]));
                stack.push_back(k);
            }, [&](int k, const auto &edges) {
                assert(stack.back() == k);
                stack.pop_back();
                assert((vector<pair<int, int>>(edges.begin(), edges.end()) == expected[k]));
            }, [&](int t) { assert(t == time++); });
            assert(stack.empty() && time == q);
            assert(all_of(visited.begin() + 1, visited.end(), [](bool seen) { return seen; }));
            dc.uf.unite(0, n - 1);
            auto before = dc.uf;
            int state = dc.uf.get_state();
            time = 0;
            dc.run([&](int t, UndoableUnionFind &uf) {
                assert(t == time++);
                auto active = states[t];
                ++active[0][n - 1];
                check(n, active, uf);
            });
            assert(time == q && dc.uf.get_state() == state && dc.uf.count() == before.count());
            for (int v = 0; v < n; ++v) {
                assert(dc.uf.root(v) == before.root(v) && dc.uf.size(v) == before.size(v));
            }
            dc.uf.undo();
            time = 0;
            dc.run([&](int t) {
                assert(t == time++);
                check(n, states[t], dc.uf);
            });
            assert(time == q && dc.uf.get_state() == 0);
        }
    }
}
