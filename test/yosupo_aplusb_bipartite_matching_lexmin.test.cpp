#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../graph/matching/bipartite_matching_lexmin.cpp"

inline void check(int l, int r, const vector<pair<int, int>> &edges) {
    BipartiteMatchingLexMin solver(l, r);
    HopcroftKarp ordinary(l, r);
    vector<vector<int>> g(l);
    for (auto [u, v] : edges) {
        solver.add_edge(u, v);
        ordinary.add_edge(u, v);
        g[u].push_back(v);
    }
    vector<int> current(l, -1), best;
    int size = -1;
    auto enumerate = [&](auto &&self, int u, int used, int count) -> void {
        if (u == l) {
            if (count > size || (count == size && current < best)) {
                size = count;
                best = current;
            }
            return;
        }
        current[u] = -1;
        self(self, u + 1, used, count);
        for (int v : g[u]) {
            if (used >> v & 1) continue;
            current[u] = v;
            self(self, u + 1, used | (1 << v), count + 1);
        }
    };
    enumerate(enumerate, 0, 0, 0);
    int ordinary_size = ordinary.max_matching();
    int lex_size = solver.max_matching();
    assert(ordinary_size == size && lex_size == size);
    auto ordinary_pairs = ordinary.get_pairs();
    assert(int(ordinary_pairs.size()) == size);
    vector<int> ordinary_right(r, -1);
    for (auto [u, v] : ordinary_pairs) {
        assert(find(g[u].begin(), g[u].end(), v) != g[u].end());
        assert(ordinary.match_left[u] == v && ordinary_right[v] == -1);
        ordinary_right[v] = u;
    }
    assert(ordinary.match_right == ordinary_right);
    assert(solver.match_left == best);
    vector<int> right(r, -1);
    vector<pair<int, int>> pairs;
    for (int u = 0; u < l; ++u) {
        if (best[u] == -1) continue;
        right[best[u]] = u;
        pairs.emplace_back(u, best[u]);
    }
    assert(solver.match_right == right && solver.get_pairs() == pairs);
    int repeated = solver.max_matching();
    assert(repeated == size && solver.match_left == best);
}

inline void check_chain() {
    int n = 100001;
    BipartiteMatchingLexMin solver(n, n);
    for (int i = 0; i < n; ++i) {
        solver.add_edge(i, (i + 1) % n);
        solver.add_edge(i, i);
    }
    int size = solver.max_matching();
    assert(size == n);
    for (int i = 0; i < n; ++i) {
        assert(solver.match_left[i] == i);
        assert(solver.match_right[i] == i);
    }
}

int main() {
    check_chain();
    BipartiteMatchingLexMin growing(3, 2);
    growing.add_edge(0, 1);
    int size = growing.max_matching();
    assert(size == 1);
    growing.add_edge(1, 1);
    growing.add_edge(1, 1);
    size = growing.max_matching();
    assert(size == 1);
    assert((growing.match_left == vector<int>{-1, 1, -1}));
    growing.add_edge(2, 0);
    size = growing.max_matching();
    assert(size == 2);
    assert((growing.match_right == vector<int>{2, 1}));
    check(3, 2, {{0, 0}, {0, 1}, {1, 0}, {2, 1}});
    for (int mask = 0; mask < (1 << 16); ++mask) {
        vector<pair<int, int>> edges;
        for (int u = 0; u < 4; ++u)
            for (int v = 0; v < 4; ++v)
                if (mask >> (4 * u + v) & 1) edges.emplace_back(u, v);
        check(4, 4, edges);
    }
    mt19937 rng(20261010);
    for (int tc = 0; tc < 2000; ++tc) {
        int l = rng() % 7, r = rng() % 7;
        vector<pair<int, int>> edges;
        for (int u = 0; u < l; ++u)
            for (int v = 0; v < r; ++v)
                if (rng() % 3 == 0) edges.emplace_back(u, v);
        shuffle(edges.begin(), edges.end(), rng);
        check(l, r, edges);
    }
}
