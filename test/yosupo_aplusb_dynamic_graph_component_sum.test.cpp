#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/dynamic/dynamic_graph_vertex_add_component_sum.cpp"

inline void check(int n, int q, int mode, mt19937 &rng) {
    vector<long long> values(n);
    for (auto &x : values) x = (int)(rng() % 21) - 10;
    DynamicGraphVertexAddComponentSum solver(values, q);
    vector<vector<int>> edges(n, vector<int>(n));
    vector<long long> expected;
    for (int t = 0; t < q; ++t) {
        int u = rng() % n, v = rng() % n;
        int type = rng() % 4;
        if (mode == 1) type = 2;
        if (mode == 2) type = 3;
        if (mode == 3) {
            type = t % 2 ? 2 : 0;
            u = 0;
            v = n - 1;
        }
        if (mode == 4) {
            type = 0;
            u = 0;
            v = n - 1;
        }
        if (type < 2 && u == v) type = 3;
        if (mode != 1 && t == q - 1) type = 3;
        if (type < 2) {
            if (type == 1 && edges[u][v]) {
                solver.erase_edge(u, v);
                --edges[u][v];
            } else {
                solver.add_edge(u, v);
                ++edges[u][v];
            }
            edges[v][u] = edges[u][v];
        } else if (type == 2) {
            long long x = (int)(rng() % 21) - 10;
            solver.add_vertex(u, x);
            values[u] += x;
        } else {
            solver.add_component_query(u);
            vector<int> queue{u};
            vector<char> seen(n);
            seen[u] = 1;
            long long sum = 0;
            for (int i = 0; i < (int)queue.size(); ++i) {
                int a = queue[i];
                sum += values[a];
                for (int b = 0; b < n; ++b) {
                    if (!edges[a][b] || seen[b]) continue;
                    seen[b] = 1;
                    queue.push_back(b);
                }
            }
            expected.push_back(sum);
        }
    }
    assert(solver.solve() == expected);
    assert(solver.solve() == expected);
}

inline void check_groups(int groups) {
    DynamicGraphVertexAddComponentSum<> graph({0, 7, 3}, 8 * groups + 2);
    vector<long long> expected;
    long long value = 0;
    for (int t = 0; t < groups; ++t) {
        graph.add_vertex(0, 2);
        value += 2;
        graph.add_edge(1, 2);
        graph.erase_edge(2, 1);
        if (t % 2 == 0) graph.add_edge(0, 1);
        else graph.erase_edge(1, 0);
        graph.add_component_query(0);
        expected.push_back(value + (t % 2 == 0 ? 7 : 0));
        graph.add_vertex(0, -3);
        value -= 3;
        graph.add_component_query(1);
        graph.add_component_query(2);
        expected.push_back(7 + (t % 2 == 0 ? value : 0));
        expected.push_back(3);
    }
    graph.add_edge(1, 2);
    graph.add_vertex(2, 8);
    assert(graph.solve() == expected);
    assert(graph.solve() == expected);
}

inline void check_widths() {
    DynamicGraphVertexAddComponentSum<signed char> tiny({120, 127, -127}, 9);
    tiny.add_edge(0, 1);
    tiny.add_edge(1, 2);
    tiny.add_component_query(2);
    tiny.add_vertex(0, 7);
    tiny.add_component_query(1);
    tiny.erase_edge(1, 0);
    tiny.add_component_query(0);
    tiny.add_component_query(2);
    tiny.add_vertex(2, 3);
    assert(tiny.solve() == vector<signed char>({120, 127, 127, 0}));

    RollbackUnionFindComponentSum<unsigned long long> uf(2, {ULLONG_MAX, 2});
    uf.unite(0, 1);
    assert(uf.get_sum(0) == 1);
    uf.add_value(1, 4);
    uf.rollback(0);
    assert(uf.get_sum(0) == ULLONG_MAX && uf.get_sum(1) == 6);
}

int main() {
    for (int groups : {0, 1, 2, 3, 7, 8, 9, 255, 256, 257, 4097}) check_groups(groups);
    check_widths();
    DynamicGraphVertexAddComponentSum parallel({1, 2}, 10);
    parallel.add_edge(0, 1);
    parallel.add_edge(1, 0);
    parallel.erase_edge(0, 1);
    parallel.add_vertex(1, 4);
    parallel.add_component_query(0);
    parallel.erase_edge(1, 0);
    parallel.add_component_query(0);
    parallel.add_vertex(0, -1);
    parallel.add_edge(0, 1);
    parallel.add_component_query(1);
    assert(parallel.solve() == vector<long long>({7, 1, 6}));

    mt19937 rng(20261010);
    for (int q : {0, 1, 2, 3, 7, 8, 9, 127, 128, 129})
        for (int mode = 0; mode < 5; ++mode)
            for (int n : {1, 2, 10}) check(n, q, mode, rng);
    for (int tc = 0; tc < 2000; ++tc) check(1 + rng() % 12, rng() % 200, 0, rng);
    DynamicGraphVertexAddComponentSum path(vector<long long>(1000, 1), 1001);
    for (int i = 0; i < 999; ++i) path.add_edge(i, i + 1);
    path.add_vertex(0, -1000);
    path.add_component_query(999);
    assert(path.solve() == vector<long long>{0});

    long long hi = numeric_limits<long long>::max();
    DynamicGraphVertexAddComponentSum cycle({-20, 0, hi - 2, 0}, 16);
    cycle.add_edge(0, 1);
    cycle.add_edge(2, 3);
    cycle.add_edge(0, 2);
    cycle.add_component_query(2);
    cycle.add_vertex(3, 3);
    cycle.add_component_query(1);
    cycle.add_edge(1, 3);
    cycle.erase_edge(0, 2);
    cycle.add_component_query(1);
    cycle.add_vertex(3, -2);
    cycle.erase_edge(1, 3);
    cycle.add_component_query(2);
    cycle.add_component_query(0);
    cycle.add_edge(0, 2);
    cycle.add_component_query(0);
    cycle.add_component_query(3);
    vector<long long> expected{hi - 22, hi - 19, hi - 19, hi - 1, -20, hi - 21, hi - 21};
    assert(cycle.solve() == expected);
    assert(cycle.solve() == expected);

    long long lo = numeric_limits<long long>::min();
    RollbackUnionFindComponentSum<> uf(3, {lo, -1, 1});
    int snapshot = uf.snapshot();
    uf.unite(0, 1);
    uf.unite(0, 2);
    uf.unite(1, 2);
    static_assert(is_same_v<decltype(uf.get_sum(0)), long long>);
    assert(uf.get_sum(0) == lo);
    uf.add_value(1, 1);
    uf.rollback(snapshot);
    assert(uf.get_sum(0) == lo && uf.get_sum(1) == 0 && uf.get_sum(2) == 1);

#if defined(__SIZEOF_INT128__)
    using Wide = __int128;
    Wide large = Wide(1) << 90;
    DynamicGraphVertexAddComponentSum<Wide> wide({large, -large}, 8);
    wide.add_component_query(0);
    wide.add_edge(0, 1);
    wide.add_vertex(1, -large);
    wide.add_component_query(0);
    wide.erase_edge(0, 1);
    wide.add_component_query(1);
    wide.add_vertex(0, large);
    wide.add_component_query(0);
    static_assert(is_same_v<decltype(wide.solve()), vector<Wide>>);
    vector<Wide> sums{large, -large, -2 * large, 2 * large};
    assert(wide.solve() == sums);
    assert(wide.solve() == sums);
#endif
}
