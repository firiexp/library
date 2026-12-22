#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/connectivity/block_cut_tree.cpp"
#include "../graph/connectivity/vertex_failure_connectivity.cpp"

void check(VertexFailureConnectivity &solver, int n, const vector<pair<int, int>> &edges) {
    solver.build();
    vector<vector<int>> g(n);
    for (auto [u, v] : edges) {
        g[u].push_back(v);
        g[v].push_back(u);
    }
    for (int x = 0; x < n; ++x) {
        for (int u = 0; u < n; ++u) {
            vector<char> seen(n);
            vector<int> queue;
            if (u != x) seen[u] = 1, queue.push_back(u);
            for (int i = 0; i < (int)queue.size(); ++i) {
                for (int v : g[queue[i]]) {
                    if (v == x || seen[v]) continue;
                    seen[v] = 1;
                    queue.push_back(v);
                }
            }
            for (int v = 0; v < n; ++v)
                assert(as_const(solver).connected_without_vertex(u, v, x) == (bool)seen[v]);
            assert(solver.component_size_without_vertex(u, x) == int(queue.size()));
        }
    }
}

void check_large(int n, int mode) {
    VertexFailureConnectivity solver(n);
    for (int v = 1; v < n; ++v) {
        if (mode == 3 && v == n / 2) continue;
        solver.add_edge(mode == 1 ? 0 : v - 1, v);
    }
    if (mode == 2) solver.add_edge(n - 1, 0);
    if (mode == 4) {
        for (int v = 2; v < n; v += 2) solver.add_edge(v - 2, v);
    }
    solver.build();
    mt19937 rng(20261010);
    for (int i = 0; i < 100000; ++i) {
        int u = rng() % n, v = rng() % n, x = rng() % n;
        bool expected = u != x && v != x;
        if (mode == 1) expected &= x != 0 || u == v;
        else if (mode != 2 && !(mode == 4 && x % 2 == 1)) {
            expected &= !(min(u, v) < x && x < max(u, v));
            if (mode == 3) expected &= (u < n / 2) == (v < n / 2);
        }
        assert(solver.connected_without_vertex(u, v, x) == expected);
        int size = 0;
        if (u != x) {
            if (mode == 1) size = x == 0 ? 1 : n - 1;
            else if (mode == 2 || (mode == 4 && x % 2 == 1)) size = n - 1;
            else {
                int l = mode == 3 && u >= n / 2 ? n / 2 : 0;
                int r = mode == 3 && u < n / 2 ? n / 2 : n;
                size = x < l || r <= x ? r - l : u < x ? x - l : r - x - 1;
            }
        }
        assert(solver.component_size_without_vertex(u, x) == size);
    }
}

void check_branches(int width, int length) {
    int n = 2 + width * length;
    VertexFailureConnectivity g(n);
    g.add_edge(0, 1);
    for (int b = 0; b < width; ++b) {
        int start = 2 + b * length;
        g.add_edge(1, start);
        g.add_edge(1, start);
        for (int v = start + 1; v < start + length; ++v) g.add_edge(v - 1, v);
        if (b % 3 == 0) g.add_edge(start + length - 1, 0);
    }
    g.build();
    assert(g.is_cut_vertex(1));
    int outside = 1 + (width + 2) / 3 * length;
    for (int b = 0; b < width; ++b) {
        int start = 2 + b * length, last = start + length - 1;
        assert(g.connected_without_vertex(start, last, 1));
        assert(g.connected_without_vertex(last, 0, 1) == (b % 3 == 0));
        assert(g.component_size_without_vertex(last, 1) == (b % 3 == 0 ? outside : length));
        for (int j = 0; j < width; ++j)
            assert(g.connected_without_vertex(last, 2 + j * length, 1) ==
                   (j == b || (j % 3 == 0 && b % 3 == 0)));
    }
    for (int b = 0; b < width; ++b)
        if (b % 3) g.add_edge(1 + (b + 1) * length, 0);
    g.build();
    assert(!g.is_cut_vertex(1));
    assert(g.connected_without_vertex(n - 1, 0, 1));
    assert(g.component_size_without_vertex(n - 1, 1) == n - 1);
}

void check_fixed(int n, const vector<pair<int, int>> &edges) {
    VertexFailureConnectivity solver(n);
    for (auto [u, v] : edges) solver.add_edge(u, v);
    check(solver, n, edges);
}

int main() {
    for (int length : {1, 8, 9, 18, 31, 32, 127, 128, 129, 1024}) check_branches(17, length);
    BlockCutTree blocks(4);
    blocks.add_edge(0, 1);
    blocks.add_edge(1, 2);
    for (int phase = 0; phase < 2; ++phase) {
        int m = blocks.build();
        assert(m == (phase == 0 ? 4 : 2));
        assert(blocks.block_count == (phase == 0 ? 3 : 2));
        vector<vector<int>> groups;
        groups.reserve(blocks.block_count);
        for (int c = 0; c < blocks.block_count; ++c) {
            auto row = blocks.nodes[c];
            groups.emplace_back(row.begin(), row.end());
        }
        for (auto &vertices : groups) sort(vertices.begin(), vertices.end());
        sort(groups.begin(), groups.end());
        if (phase == 0) {
            assert((groups == vector<vector<int>>{{0, 1}, {1, 2}, {3}}));
            assert(blocks.id[1] == blocks.block_count && blocks.rev[blocks.id[1]] == 1);
            auto node = blocks.nodes[blocks.id[1]];
            assert(node.size() == 1 && node[0] == 1);
            blocks.add_edge(2, 0);
        } else {
            assert((groups == vector<vector<int>>{{0, 1, 2}, {3}}));
        }
    }
    check_fixed(12, {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 5}, {5, 3},
                     {4, 6}, {6, 7}, {4, 8}, {8, 9}, {10, 11}, {3, 3}, {6, 7}});
    check_fixed(10, {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {3, 5}, {1, 6}, {6, 7}, {6, 8}});
    for (int n = 0; n <= 6; ++n) {
        vector<pair<int, int>> possible;
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v) possible.emplace_back(u, v);
        for (unsigned mask = 0; mask < (1u << possible.size()); ++mask) {
            VertexFailureConnectivity solver(n);
            vector<pair<int, int>> edges;
            for (int i = 0; i < (int)possible.size(); ++i) {
                if (!(mask >> i & 1)) continue;
                auto [u, v] = possible[i];
                solver.add_edge(u, v);
                edges.emplace_back(u, v);
            }
            check(solver, n, edges);
        }
    }
    mt19937 rng(20261010);
    for (int tc = 0; tc < 500; ++tc) {
        int n = 1 + rng() % 10;
        VertexFailureConnectivity solver(n);
        vector<pair<int, int>> edges;
        for (int phase = 0; phase < 3; ++phase) {
            for (int i = rng() % 20; i > 0; --i) {
                int u = rng() % n, v = rng() % n;
                solver.add_edge(u, v);
                edges.emplace_back(u, v);
            }
            check(solver, n, edges);
        }
    }
    for (int mode = 0; mode < 5; ++mode) check_large(200000, mode);
}
