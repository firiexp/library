#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 2;
#include "../flow/min_cut/gomory_hu_tree.cpp"

using Tree = GomoryHuTree<long long>;
using Edge = Tree::Edge;

void check(int n, const vector<Edge> &edges) {
    const Tree tree(n, edges);
    assert(int(tree.edges().size()) == n - 1);
    for (int i = 1; i < n - 1; ++i) assert(tree.edges()[i - 1].capacity <= tree.edges()[i].capacity);
    vector<vector<pair<int, long long>>> graph(n);
    for (auto [u, v, capacity] : tree.edges()) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v && capacity >= 0);
        graph[u].emplace_back(v, capacity);
        graph[v].emplace_back(u, capacity);
    }
    for (int s = 0; s < n; ++s) {
        vector<int> order{s}, parent(n, -1);
        vector<long long> path_min(n, LLONG_MAX);
        parent[s] = s;
        for (int i = 0; i < int(order.size()); ++i) {
            int v = order[i];
            for (auto [u, capacity] : graph[v]) if (u != parent[v]) {
                assert(parent[u] == -1);
                parent[u] = v;
                path_min[u] = min(path_min[v], capacity);
                order.push_back(u);
            }
        }
        assert(int(order.size()) == n);
        for (int t = s + 1; t < n; ++t) {
            long long expected = LLONG_MAX;
            for (int mask = 0; mask < (1 << n); ++mask) {
                if (!(mask >> s & 1) || (mask >> t & 1)) continue;
                __int128 value = 0;
                for (auto [u, v, capacity] : edges)
                    if (((mask >> u) ^ (mask >> v)) & 1) value += capacity;
                if (value < expected) expected = value;
            }
            assert(tree.min_cut(s, t) == expected);
            assert(tree.min_cut(t, s) == expected);
            assert(path_min[t] == expected);
            for (int direction = 0; direction < 2; ++direction) {
                int source = direction ? t : s, sink = direction ? s : t;
                auto side = tree.min_cut_side(source, sink);
                assert(int(side.size()) == n && side[source] && !side[sink]);
                __int128 value = 0;
                for (auto [u, v, capacity] : edges)
                    if (side[u] != side[v]) value += capacity;
                assert(value == expected);
                assert(tree.min_cut(source, sink) == expected);
            }
        }
    }
    for (auto [s, t, capacity] : tree.edges()) {
        vector<char> seen(n);
        vector<int> order{s};
        seen[s] = true;
        for (int i = 0; i < int(order.size()); ++i) {
            int v = order[i];
            for (auto [u, weight] : graph[v]) {
                if ((v == s && u == t) || seen[u]) continue;
                seen[u] = true;
                order.push_back(u);
            }
        }
        __int128 value = 0;
        for (auto [u, v, weight] : edges) if (seen[u] != seen[v]) value += weight;
        assert(value == capacity);
    }
}

int main() {
    check(1, {});
    check(1, {{0, 0, LLONG_MAX}});
    check(5, {});
    check(4, {{0, 1, 0}, {1, 1, 7}, {2, 3, 3}, {2, 3, 4}, {3, 2, 5}});
    check(3, {{0, 1, 3}, {1, 2, 4}, {0, 2, 2}});
    check(5, {{0, 1, 2}, {1, 2, 2}, {2, 3, 2}, {3, 4, 2}});
    check(5, {{0, 1, 0}, {1, 2, 0}, {2, 3, 0}, {3, 4, 0}});
    check(3, {{0, 1, LLONG_MAX / 2}, {1, 2, LLONG_MAX / 2}, {2, 0, LLONG_MAX / 2}});
    check(2, {{1, 0, LLONG_MAX}});
    check(3, {{0, 1, LLONG_MAX - 3}, {1, 0, 1}, {0, 2, 2}, {1, 2, 3}});
    check(3, {{0, 1, LLONG_MAX - 3}, {1, 0, 1}, {0, 2, 3}, {1, 2, 2}});
    check(4, {{1, 0, LLONG_MAX / 2}, {0, 2, 1}, {0, 1, LLONG_MAX / 2 - 1},
              {2, 1, 1}, {0, 3, 1}, {3, 1, 1}, {2, 3, 1}});
    check(4, {{0, 1, LLONG_MAX - 2}, {0, 2, 1}, {2, 1, 1}, {0, 3, 1}, {3, 1, 1}, {2, 3, 1}});
    check(4, {{0, 1, LLONG_MAX / 2}, {0, 2, LLONG_MAX / 2}, {0, 3, LLONG_MAX / 2},
              {1, 2, 1}, {2, 3, 1}, {3, 1, 1}});
    check(8, {{0, 1, 7}, {1, 2, 9}, {2, 0, 3}, {2, 3, 8}, {3, 2, 1}, {3, 4, 6},
              {4, 5, 2}, {5, 6, 5}, {3, 5, 1}, {3, 6, 3}, {6, 7, 0}, {0, 0, 99}});
    for (int n = 1; n <= 5; ++n) {
        vector<pair<int, int>> pairs;
        for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) pairs.emplace_back(u, v);
        for (int mask = 0; mask < (1 << pairs.size()); ++mask) {
            vector<Edge> edges;
            for (int i = 0; i < int(pairs.size()); ++i) if (mask >> i & 1)
                edges.push_back({pairs[i].first, pairs[i].second, 1});
            check(n, edges);
        }
    }
    for (int n : {6, 7, 8, 9}) {
        for (int weight : {0, 1, 7, 8, 9, 16}) {
            vector<Edge> edges;
            for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) {
                int capacity = (i < n / 2) == (j < n / 2) ? 8 : weight;
                edges.push_back({i, j, capacity});
            }
            check(n, edges);
        }
    }
    mt19937 rng(348);
    for (int trial = 0; trial < 1200; ++trial) {
        int n = 1 + rng() % 8;
        vector<Edge> edges;
        for (int m = rng() % 25; m > 0; --m)
            edges.push_back({int(rng() % n), int(rng() % n), (long long)(rng() % 10)});
        check(n, edges);
        vector<int> permutation(n);
        iota(permutation.begin(), permutation.end(), 0);
        shuffle(permutation.begin(), permutation.end(), rng);
        for (auto &e : edges) e.u = permutation[e.u], e.v = permutation[e.v];
        shuffle(edges.begin(), edges.end(), rng);
        check(n, edges);
    }
    GomoryHuTree<int> narrow(3, {{0, 1, 100}, {1, 2, 70}});
    assert(narrow.min_cut(0, 2) == 70);
    assert(narrow.min_cut_side(0, 2) == vector<bool>({true, true, false}));
    vector<Edge> chain;
    for (int u = 0; u < 20000; u += 2) {
        chain.push_back({u, u + 1, 4});
        chain.push_back({u + 1, u + 2, 7});
        chain.push_back({u + 2, u, 9});
    }
    Tree cactus(20001, chain);
    for (int v = 1; v <= 20000; ++v) assert(cactus.min_cut(0, v) == (v % 2 ? 11 : 13));
    auto side = cactus.min_cut_side(0, 20000);
    assert(side[0] && !side[20000]);
    long long value = 0;
    for (auto [u, v, cap] : chain) if (side[u] != side[v]) value += cap;
    assert(value == 13);
}
