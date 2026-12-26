#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../graph/shortest_path/grid_bfs.cpp"
#include "../graph/shortest_path/generated_shortest_path.cpp"
#include "../graph/shortest_path/dijkstra.cpp"
#include "../graph/shortest_path/bfs01.cpp"

template<class T>
inline void check_paths(const ShortestPaths<T> &result, const vector<int> &sources,
                 const vector<vector<edge<T>>> &g) {
    assert(result.path_to(-1).empty() && result.path_to(g.size()).empty());
    for (int t = 0; t < (int)g.size(); ++t) {
        auto path = result.path_to(t);
        if (result.dist[t] == INF<T>) {
            assert(path.empty() && result.parent[t] == -1);
            continue;
        }
        assert(!path.empty() && path.back() == t && path.size() <= g.size());
        assert(find(sources.begin(), sources.end(), path.front()) != sources.end());
        assert(result.dist[path.front()] == T(0) && result.parent[path.front()] == -1);
        for (int i = 1; i < (int)path.size(); ++i) {
            int u = path[i - 1], v = path[i];
            bool found = false;
            for (auto e : g[u]) if (e.to == v && result.dist[u] + e.cost == result.dist[v]) found = true;
            assert(found);
        }
    }
}

template<class T>
inline void check_target(const ShortestPath<T> &result, int t,
                  const ShortestPaths<T> &full, const vector<int> &sources,
                  const vector<vector<edge<T>>> &g) {
    assert(result.dist == full.dist[t] && result.path == full.path_to(t));
    if (result.dist == INF<T>) {
        assert(result.path.empty());
        return;
    }
    assert(!result.path.empty() && result.path.back() == t && result.path.size() <= g.size());
    assert(find(sources.begin(), sources.end(), result.path.front()) != sources.end());
    T sum = 0;
    for (int i = 1; i < (int)result.path.size(); ++i) {
        int u = result.path[i - 1], v = result.path[i];
        T cost = INF<T>;
        for (auto e : g[u]) if (e.to == v) cost = min(cost, e.cost);
        assert(cost != INF<T>);
        sum += cost;
    }
    assert(sum == result.dist);
}

template<class T>
inline void check_large_queue() {
    mt19937_64 rng(230931);
    for (int round = 0; round < 40; ++round) {
        int n = 145 + rng() % 157;
        vector<vector<edge<T>>> g(n);
        vector<int> sources{0, 0};
        if (round % 2) for (int v = 1; v < 62 + round % 7; ++v) sources.push_back(v);
        for (int v = n - 2; v > 0; --v) g[0].emplace_back(v, INF<T> - v);
        for (int i = 0; i < n * 12; ++i) {
            int u = rng() % n, v = rng() % (n - 1);
            T w = i % 4 ? rng() % (1ULL << (rng() % 26)) : rng() % 17;
            g[u].emplace_back(v, w);
        }
        for (int v = 1; v < n - 1; ++v) {
            g[0].emplace_back(v, 1024 - v);
            g[0].emplace_back(v, 1023 - v);
        }
        vector<T> dist(n, INF<T>);
        for (int s : sources) dist[s] = 0;
        vector<int> done(n), calls(n);
        for (int i = 0; i < n; ++i) {
            int v = -1;
            for (int u = 0; u < n; ++u) {
                if (!done[u] && (v < 0 || dist[u] < dist[v])) v = u;
            }
            if (v < 0 || dist[v] == INF<T>) break;
            done[v] = 1;
            for (const auto &e : g[v]) {
                if (e.cost < INF<T> - dist[v]) dist[e.to] = min(dist[e.to], T(dist[v] + e.cost));
            }
        }
        auto adj = [&](int v, auto emit) {
            ++calls[v];
            assert(calls[v] == 1);
            for (const auto &e : g[v]) emit(e.to, e.cost);
        };
        auto full = dijkstra_generated<T>(n, sources, adj);
        assert(full.dist == dist && calls == done);
        check_paths(full, sources, g);
        for (int t : {0, n - 1, int(rng() % n)}) {
            fill(calls.begin(), calls.end(), 0);
            check_target(dijkstra_generated_to<T>(n, sources, t, adj), t, full, sources, g);
            assert(calls[t] == 0);
        }
    }
}

int main() {
    check_large_queue<int>();
    check_large_queue<unsigned long long>();
    check_large_queue<double>();
    auto unit_edges = [](int v, auto emit) { if (v < 3) emit(v + 1); };
    auto weighted_edges = [](int v, auto emit) { if (v < 3) emit(v + 1, 1); };
    vector<int> from_two{0, 1, 0, 1};
    assert(bfs_generated(4, {0, 2}, unit_edges).dist == from_two);
    assert(bfs01_generated(4, {0, 2}, weighted_edges).dist == from_two);
    assert(dijkstra_generated<int>(4, {0, 2}, weighted_edges).dist == from_two);
    assert(bfs_generated_to(4, {0, 2}, 3, unit_edges).path == vector<int>({2, 3}));
    assert(bfs01_generated_to(4, {0, 2}, 3, weighted_edges).path == vector<int>({2, 3}));
    assert(dijkstra_generated_to<int>(4, {0, 2}, 3, weighted_edges).path == vector<int>({2, 3}));
    assert(bfs_generated(4, {}, unit_edges).dist == vector<int>(4, INF<int>));
    assert(bfs01_generated_to(4, {}, 3, weighted_edges).path.empty());
    assert(dijkstra_generated_to<int>(4, {}, 3, weighted_edges).dist == INF<int>);
    mt19937 rng(235);
    for (int trial = 0; trial < 1500; ++trial) {
        int n = rng() % 25;
        vector<vector<edge<long long>>> g(n);
        vector<vector<long long>> floyd(n, vector<long long>(n, INF<long long>));
        for (int v = 0; v < n; ++v) floyd[v][v] = 0;
        int mode = trial % 3;
        if (n) for (int i = rng() % (n * n + 1); i > 0; --i) {
            int u = rng() % n, v = rng() % n;
            long long w = mode == 0 ? 1 : rng() % (mode == 1 ? 2 : 100);
            g[u].emplace_back(v, w);
            floyd[u][v] = min(floyd[u][v], w);
        }
        for (int k = 0; k < n; ++k) for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v) {
            floyd[u][v] = min(floyd[u][v], floyd[u][k] + floyd[k][v]);
        }
        vector<int> sources;
        if (n) for (int i = rng() % (n + 3); i > 0; --i) sources.push_back(rng() % n);
        vector<long long> expected(n, INF<long long>), initial = expected;
        for (int s : sources) {
            initial[s] = 0;
            for (int v = 0; v < n; ++v) expected[v] = min(expected[v], floyd[s][v]);
        }
        assert(dijkstra_from_distances(initial, g) == expected);
        vector<int> calls(n);
        auto edges = [&](int v, auto emit) {
            ++calls[v];
            assert(calls[v] == 1);
            for (auto e : g[v]) emit(e.to, e.cost);
        };
        auto result = dijkstra_generated<long long>(n, sources, edges);
        assert(result.dist == expected);
        check_paths(result, sources, g);
        for (int t = 0; t < n; ++t) {
            fill(calls.begin(), calls.end(), 0);
            check_target(dijkstra_generated_to<long long>(n, sources, t, edges), t, result, sources, g);
            assert(calls[t] == 0);
        }
        if (mode <= 1) {
            fill(calls.begin(), calls.end(), 0);
            auto binary = bfs01_generated<long long>(n, sources, edges);
            assert(binary.dist == expected);
            check_paths(binary, sources, g);
            for (int t = 0; t < n; ++t) {
                fill(calls.begin(), calls.end(), 0);
                check_target(bfs01_generated_to<long long>(n, sources, t, edges), t, binary, sources, g);
                assert(calls[t] == 0);
            }
        }
        if (mode == 0) {
            fill(calls.begin(), calls.end(), 0);
            auto unweighted = bfs_generated(n, sources, [&](int v, auto emit) {
                ++calls[v];
                assert(calls[v] == 1);
                for (auto e : g[v]) emit(e.to);
            });
            vector<vector<edge<int>>> unit(n);
            for (int v = 0; v < n; ++v) {
                assert(unweighted.dist[v] == (expected[v] == INF<long long> ? INF<int> : expected[v]));
                for (auto e : g[v]) unit[v].emplace_back(e.to, 1);
            }
            check_paths(unweighted, sources, unit);
            for (int t = 0; t < n; ++t) {
                fill(calls.begin(), calls.end(), 0);
                auto target = bfs_generated_to(n, sources, t, [&](int v, auto emit) {
                    ++calls[v];
                    assert(calls[v] == 1 && v != t);
                    for (auto e : g[v]) emit(e.to);
                });
                check_target(target, t, unweighted, sources, unit);
            }
        }
        if (n) {
            auto emit_edges = [&](int v, auto emit) { for (auto e : g[v]) emit(e.to, e.cost); };
            assert(dijkstra_generated<long long>(n, 0, emit_edges).dist == floyd[0]);
            if (mode <= 1) assert(bfs01_generated<long long>(n, 0, emit_edges).dist == bfs01(0, g));
        }
    }
    for (int trial = 0; trial < 500; ++trial) {
        int h = 1 + rng() % 12, w = 1 + rng() % 12;
        vector<string> grid(h, string(w, '.'));
        for (auto &row : grid) for (auto &cell : row) if (rng() % 3 == 0) cell = '#';
        vector<pair<int, int>> sources;
        vector<int> ids;
        for (int i = rng() % 5; i > 0; --i) {
            int r = rng() % h, c = rng() % w;
            sources.emplace_back(r, c);
            if (grid[r][c] != '#') ids.push_back(r * w + c);
        }
        auto passable = [&](int r, int c) {
            assert(0 <= r && r < h && 0 <= c && c < w);
            return grid[r][c] != '#';
        };
        vector<vector<edge<int>>> g(h * w);
        for (int r = 0; r < h; ++r) for (int c = 0; c < w; ++c) {
            if (!passable(r, c)) continue;
            for (auto [dr, dc] : {pair<int, int>{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
                int nr = r + dr, nc = c + dc;
                if (0 <= nr && nr < h && 0 <= nc && nc < w && passable(nr, nc)) g[r * w + c].emplace_back(nr * w + nc, 1);
            }
        }
        vector<int> initial(h * w, INF<int>);
        for (int id : ids) initial[id] = 0;
        auto expected = dijkstra_from_distances(initial, g);
        auto result = grid_bfs(h, w, sources, passable);
        check_paths(result.paths, ids, g);
        for (int r = 0; r < h; ++r) for (int c = 0; c < w; ++c) {
            assert(result.dist(r, c) == expected[r * w + c]);
            vector<pair<int, int>> path;
            for (int id : result.paths.path_to(r * w + c)) path.emplace_back(id / w, id % w);
            assert(result.path_to(r, c) == path);
            auto target = grid_bfs_to(h, w, sources, r, c, passable);
            assert(target.dist == expected[r * w + c] && target.path == path);
        }
        assert(result.path_to(h, 0).empty());
        int sr = rng() % h, sc = rng() % w;
        auto single = grid_bfs(h, w, sr, sc, passable);
        fill(initial.begin(), initial.end(), INF<int>);
        if (passable(sr, sc)) initial[sr * w + sc] = 0;
        assert(single.paths.dist == dijkstra_from_distances(initial, g));
        check_paths(single.paths, vector<int>{sr * w + sc}, g);
        int tr = rng() % h, tc = rng() % w;
        auto target = grid_bfs_to(h, w, sr, sc, tr, tc, passable);
        assert(target.dist == single.dist(tr, tc) && target.path == single.path_to(tr, tc));
    }
    auto empty = grid_bfs(0, 5, vector<pair<int, int>>{}, [](int, int) { assert(false); return true; });
    assert(empty.paths.dist.empty() && empty.path_to(0, 0).empty());
    auto overflow = dijkstra_generated<long long>(3, 0, [](int v, auto emit) {
        if (v == 0) { emit(1, INF<long long> - 1); emit(2, LLONG_MAX); }
        if (v == 1) emit(2, LLONG_MAX);
    });
    assert(overflow.dist[1] == INF<long long> - 1 && overflow.dist[2] == INF<long long>);
    int width = 9;
    auto layers = bfs01_generated(2 * width, 0, [&](int v, auto emit) {
        int layer = v / width, column = v % width;
        if (column + 1 < width) emit(v + 1, layer);
        if (column == 3) emit((1 - layer) * width + column, 0);
        if (column > 0) emit(v - 1, 1);
    });
    assert(layers.dist[width + 8] == 5 && layers.dist[8] == 0);
    auto single = bfs_generated(1, 0, [](int, auto) {});
    assert(single.path_to(0) == vector<int>{0});
    auto no_edges = [](int, auto) { assert(false); };
    assert(bfs_generated_to(1, 0, 0, no_edges).path == vector<int>{0});
    assert(bfs01_generated_to(1, 0, 0, no_edges).path == vector<int>{0});
    assert(dijkstra_generated_to<long long>(1, 0, 0, no_edges).path == vector<int>{0});
    auto shorter = [](int v, auto emit) {
        assert(v != 1);
        if (v == 0) { emit(1, 1); emit(2, 0); }
        if (v == 2) { emit(1, 0); emit(2, 0); }
    };
    auto binary_target = bfs01_generated_to(3, 0, 1, shorter);
    auto weighted_target = dijkstra_generated_to<long long>(3, 0, 1, shorter);
    assert(binary_target.dist == 0 && binary_target.path == vector<int>({0, 2, 1}));
    assert(weighted_target.dist == 0 && weighted_target.path == vector<int>({0, 2, 1}));
    auto unweighted_target = bfs_generated_to(3, vector<int>{0, 0, 1}, 1, [](int v, auto emit) {
        assert(v == 0);
        emit(2);
    });
    assert(unweighted_target.dist == 0 && unweighted_target.path == vector<int>{1});
    auto capped = dijkstra_generated_to<long long>(3, 0, 2, [](int v, auto emit) {
        if (v == 0) emit(1, INF<long long> - 1);
        if (v == 1) emit(2, LLONG_MAX);
    });
    assert(capped.dist == INF<long long> && capped.path.empty());
    for (auto shape : {pair<int, int>{1, 5}, {5, 1}, {1, 1}}) {
        int h = shape.first, w = shape.second;
        auto open = grid_bfs_to(h, w, 0, 0, h - 1, w - 1, [](int, int) { return true; });
        assert(open.dist == h + w - 2 && (int)open.path.size() == h + w - 1);
        auto wall = [&](int r, int c) { return r != h - 1 || c != w - 1; };
        auto blocked = grid_bfs_to(h, w, 0, 0, h - 1, w - 1, wall);
        assert(blocked.dist == INF<int> && blocked.path.empty());
        auto blocked_sources = grid_bfs_to(h, w, vector<pair<int, int>>{{h - 1, w - 1}, {h - 1, w - 1}}, 0, 0, wall);
        assert(blocked_sources.dist == INF<int> && blocked_sources.path.empty());
    }
    vector<pair<int, int>> none;
    auto never = [](int, int) { assert(false); return false; };
    auto thin = grid_bfs(INT_MAX, 0, none, never);
    assert(thin.paths.parent.empty() && thin.path_to(-1, 0).empty());
    auto absent = grid_bfs_to(1, INT_MAX, none, 0, INT_MAX - 1, never);
    assert(absent.dist == INF<int> && absent.path.empty());
    auto same = grid_bfs_to(INT_MAX, 1, INT_MAX - 1, 0, INT_MAX - 1, 0,
                            [](int, int) { return true; });
    assert(same.dist == 0 && same.path.size() == 1 && same.path[0] == make_pair(INT_MAX - 1, 0));
    auto blocked = grid_bfs_to(1, INT_MAX, 0, 0, 0, INT_MAX - 1, [](int, int c) { return c > 0; });
    assert(blocked.dist == INF<int> && blocked.path.empty());
    int calls = 0;
    auto free_cell = [state = make_unique<int>(3), &calls](int r, int c) {
        ++calls;
        return r != 0 || c != *state;
    };
    vector<pair<int, int>> repeated(100000, {0, 0});
    repeated.emplace_back(0, 3);
    auto board = grid_bfs(2, 7, repeated, [&](int r, int c) { return free_cell(r, c); });
    assert(calls <= 4 * 14 + 2);
    calls = 0;
    auto goal = grid_bfs_to(2, 7, repeated, 0, 6, std::move(free_cell));
    assert(calls <= 15 && goal.dist == 8 && goal.path == board.path_to(0, 6));
    assert(board.path_to(0, 3).empty() && board.path_to(0, INT_MIN).empty());
    vector<pair<int, int>> reverse_path;
    reverse_path.reserve(50000);
    for (int c = 49999; c >= 0; --c) reverse_path.emplace_back(0, c);
    auto row = grid_bfs(1, 50000, 0, 49999, [](int, int) { return true; });
    assert(row.path_to(0, 0) == reverse_path);
    auto end = grid_bfs_to(1, 50000, 0, 49999, 0, 0, [](int, int) { return true; });
    assert(end.dist == 49999 && end.path == reverse_path);
}
