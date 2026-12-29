#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/dynamic/offlinedynamicconnectivity.cpp"

inline void check(int n, const vector<vector<int>> &count, const UndoableUnionFind &uf) {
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

inline void check_history() {
    {
        UndoableUnionFind a(8);
        a.unite(1, 2);
        a.unite(2, 1);
        int mark = a.snapshot();
        a.unite(3, 4);
        a.unite(2, 4);
        a.unite(2, 3);
        auto b = a;
        a.rollback();
        assert(a.get_state() == mark && a.same(1, 2) && !a.same(3, 4));
        b.undo();
        assert(b.size(4) == 4);
        a = b;
        b.rollback(0);
        assert(b.count() == 8 && a.size(1) == 4);
        a.undo();
        a.unite(5, 6);
        a.rollback(mark);
        assert(a.count() == 7 && !a.same(3, 4) && !a.same(5, 6));
        a.undo();
        assert(a.same(1, 2));
        a.undo();
        assert(a.count() == 8);
    }
    constexpr int n = 16;
    mt19937 rng(5231);
    UndoableUnionFind uf(n);
    vector<array<int, n>> states(1);
    iota(states[0].begin(), states[0].end(), 0);
    for (int step = 0; step < 30000; ++step) {
        int op = rng() % 16;
        if (states.size() == 1 || op < 12) {
            auto next = states.back();
            int u = rng() % n, v = rng() % n;
            if (op < 4) v = u;
            int a = next[u], b = next[v];
            auto r = uf.unite(u, v);
            assert(bool(r) == (a != b));
            if (a != b) {
                if (count(next.begin(), next.end(), a) < count(next.begin(), next.end(), b)) swap(a, b);
                assert(r.keep == a && r.absorbed == b);
                for (int &x : next) if (x == b) x = a;
            } else assert(r.keep == a && r.absorbed == -1);
            states.push_back(next);
        } else if (op < 15) {
            uf.undo();
            states.pop_back();
        } else {
            int to = rng() % states.size();
            uf.rollback(to);
            states.resize(to + 1);
        }
        const auto &now = states.back();
        assert(uf.get_state() == int(states.size()) - 1);
        assert(uf.count() == int(set<int>(now.begin(), now.end()).size()));
        for (int v = 0; v < n; ++v) {
            assert(uf.root(v) == now[v]);
            assert(uf.size(v) == count(now.begin(), now.end(), now[v]));
        }
    }
    uf.rollback(0);
    for (int i = 0; i < 100000; ++i) uf.unite(0, 0);
    int saved = uf.snapshot();
    uf.unite(0, 1);
    for (int i = 0; i < 100000; ++i) uf.unite(1, 0);
    uf.rollback(saved + 9);
    uf.undo();
    assert(uf.get_state() == saved + 8 && uf.same(0, 1));
    uf.rollback();
    assert(uf.get_state() == saved && !uf.same(0, 1));
    uf.rollback(1);
    uf.undo();
    assert(uf.get_state() == 0 && uf.count() == n);
}

inline void check_open_edges() {
    graph_detail::EdgeTimeline timeline(33);
    vector<pair<int, int>> edges;
    mt19937 rng(165);
    for (int i = 0; i < 4096; ++i) {
        int u = i / 128 * (1 << 24), v = INT_MAX - (i % 128) * 19;
        edges.emplace_back(u, v);
    }
    edges.emplace_back(0, 0);
    edges.emplace_back(INT_MAX, INT_MAX);
    shuffle(edges.begin(), edges.end(), rng);
    for (auto [u, v] : edges) {
        timeline.insert(0, v, u);
        timeline.insert(0, u, v);
        timeline.erase(1, u, v);
    }
    auto sorted = edges;
    sort(sorted.begin(), sorted.end());
    for (bool ordered : {true, false, true}) {
        timeline.build(ordered);
        int visited = 0;
        timeline.dfs([&](int k, const auto &range) {
            if (k == 2 || k == 96) {
                auto actual = vector<pair<int, int>>(range.begin(), range.end());
                assert(actual == (ordered ? sorted : edges));
                ++visited;
            } else assert(range.size() == 0);
        }, [](int, const auto &) {}, [](int) {});
        assert(visited == 2);
        int time = 0;
        timeline.dfs([](int, const auto &) {}, [](int, const auto &) {}, [&](int t) {
            assert(t == time);
            ++time;
        }, 2);
        assert(time == 32);
    }
}

inline void check_rebuild() {
    constexpr int q = 41, n = 4096;
    OfflineDynamicConnectivity dc(n, q);
    for (int i = 0; i < n; ++i) {
        dc.insert(0, 0, i);
        dc.insert(0, i, 0);
        dc.erase(0, i, 0);
    }
    dc.build();
    auto kept = OfflineDynamicConnectivity::EdgeRange{};
    dc.dfs([&](int k, const auto &edges) {
        if (k == 2) kept = edges;
    }, [](int, const auto &) {}, [](int) {});
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    mt19937 rng(304);
    shuffle(order.begin(), order.end(), rng);
    for (int v : order) {
        dc.erase(1, v, 0);
        dc.insert(1, v, 1);
        dc.erase(1, 1, v);
    }
    int index = 0;
    for (auto it = kept.begin(); it != kept.end();) {
        assert(it->first == 0 && it->second == index);
        auto prev = it++;
        assert(*prev == make_pair(0, index));
        ++index;
    }
    assert(index == n);
    dc.build();
    dc.run([&](int t) { assert(dc.uf.count() == (t == 0 ? 1 : n)); });
    for (int v : order) dc.insert(3, v, n - 1);
    dc.build();
    dc.run([&](int t) { assert(dc.uf.count() == (t == 1 || t == 2 ? n : 1)); });
    for (int v : order) dc.erase(q, n - 1, v);
    dc.insert(q, 11, 14);
    dc.build();
    dc.run([&](int t, const auto &uf) {
        assert(uf.get_state() == (t == 1 || t == 2 ? 0 : n));
        assert(uf.count() == (t == 1 || t == 2 ? n : 1));
    });
    assert(dc.uf.get_state() == 0 && dc.uf.count() == n);
}

int main() {
    check_open_edges();
    check_rebuild();
    check_history();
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
            }, [&](int t) {
                assert(t == time);
                ++time;
            });
            assert(stack.empty() && time == q);
            assert(all_of(visited.begin() + 1, visited.end(), [](bool seen) { return seen; }));
            dc.uf.unite(0, n - 1);
            auto before = dc.uf;
            int state = dc.uf.get_state();
            time = 0;
            dc.run([&](int t, UndoableUnionFind &uf) {
                assert(t == time);
                ++time;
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
                assert(t == time);
                ++time;
                check(n, states[t], dc.uf);
            });
            assert(time == q && dc.uf.get_state() == 0);
        }
    }
}
