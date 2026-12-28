#define STANDALONE

#include <queue>
#include <algorithm>
#include <cassert>
#include <random>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/matching/hopcroft_karp.cpp"

inline void repeated_matching_check() {
    mt19937 rng(55);
    for (int l = 0; l <= 6; ++l) {
        for (int r = 0; r <= 6; ++r) {
            HopcroftKarp hk(l, r);
            vector<vector<bool>> edges(l, vector<bool>(r));
            for (int step = 0; step < 25; ++step) {
                if (l && r && step > 0) {
                    int u = rng() % l, v = rng() % r;
                    hk.add_edge(u, v);
                    edges[u][v] = true;
                }
                vector<bool> possible(1 << r);
                possible[0] = true;
                for (int u = 0; u < l; ++u) {
                    auto next = possible;
                    for (int mask = 0; mask < (1 << r); ++mask) {
                        if (!possible[mask]) continue;
                        for (int v = 0; v < r; ++v)
                            if (edges[u][v] && !(mask >> v & 1)) next[mask | (1 << v)] = true;
                    }
                    possible = next;
                }
                int expected = 0;
                for (int mask = 0; mask < (1 << r); ++mask) {
                    if (!possible[mask]) continue;
                    int size = 0;
                    for (int v = 0; v < r; ++v) size += mask >> v & 1;
                    expected = max(expected, size);
                }
                for (int repeat = 0; repeat < 2; ++repeat) {
                    int size = hk.max_matching();
                    assert(size == expected);
                    auto pairs = hk.get_pairs();
                    assert(int(pairs.size()) == expected);
                    vector<bool> used_l(l), used_r(r);
                    for (auto [u, v] : pairs) {
                        assert(edges[u][v] && !used_l[u] && !used_r[v]);
                        used_l[u] = used_r[v] = true;
                        assert(hk.match_left[u] == v && hk.match_right[v] == u);
                    }
                }
            }
        }
    }
}

inline void residual_paths_check() {
    const vector<pair<int, int>> edges = {{3, 4}, {0, 2}, {4, 3}, {0, 1}, {1, 4}, {4, 4},
                                          {1, 0}, {2, 4}, {2, 2}, {3, 3}, {1, 1}, {0, 0}};
    for (int k : {1, 10, 31, 32, 33}) {
        int n = 5 * k;
        HopcroftKarp part(n + 1, n + 1);
        for (int j = 0; j < k; ++j) {
            for (auto [u, v] : edges) part.add_edge(5 * j + u, 5 * j + v);
        }
        for (int count : {0, 1, 8192, 16501}) {
            auto hk = part;
            for (int i = 0; i < count; ++i) hk.add_edge(n, n);
            int answer = hk.max_matching();
            assert(answer == n + (count > 0));
            for (int i = 0; i < n; ++i) {
                int v = hk.match_left[i];
                assert(v >= 0 && hk.match_right[v] == i && v / 5 == i / 5);
                assert(find(edges.begin(), edges.end(), make_pair(i % 5, v % 5)) != edges.end());
            }
        }
    }
    HopcroftKarp hk(5, 5);
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j)
            if ((i < 3) == (j < 2)) hk.add_edge(i, j);
    auto [a, b] = hk.minimum_vertex_cover();
    assert((a == vector<int>{3, 4} && b == vector<int>{0, 1}));
    hk.add_edge(1, 4);
    int size = hk.max_matching();
    assert(size == 5);
}

inline void mixed_path_lengths_check() {
    vector<int> lengths = {4, 5, 6, 7, 8, 9, 15, 16, 17, 32, 257};
    int n = 0;
    for (int len : lengths) n += len;
    HopcroftKarp hk(n, n);
    int start = 0;
    for (int len : lengths) {
        for (int i = 1; i < len; ++i) hk.add_edge(start + i, start + i - 1);
        start += len;
    }
    int count = hk.max_matching();
    assert(count == n - int(lengths.size()));
    for (int i = 0; i < n; ++i) hk.add_edge(i, i);
    count = hk.max_matching();
    assert(count == n);
    for (int i = 0; i < n; ++i) assert(hk.match_left[i] == i && hk.match_right[i] == i);
}

inline void competing_paths_check() {
    const int k = 16, len = 384;
    const int matched = k + 3 * len + 4;
    HopcroftKarp hk(matched + 3, matched + 2);
    for (int i = 0; i < matched; ++i) {
        hk.add_edge(i, i);
        hk.match_left[i] = hk.match_right[i] = i;
    }
    for (int i = 0; i < k; ++i)
        for (int j = 0; j < k; ++j) if (i != j) hk.add_edge(i, j);
    hk.add_edge(0, matched);
    for (int t = 0; t < 3; ++t) {
        int a = k + t * len, b = t < 2 ? a + len : matched;
        hk.add_edge(matched + t, a);
        for (int j = a + 1; j < b; ++j) hk.add_edge(j - 1, j);
        hk.add_edge(b - 1, t == 2 ? matched + 1 : t);
    }
    int n = hk.max_matching();
    assert(n == matched + 2);
    auto [left, right] = hk.minimum_vertex_cover();
    assert(int(left.size() + right.size()) == n);
    for (int j = 0; j < n; ++j) {
        int i = hk.match_right[j];
        assert(0 <= i && i < n + 1 && hk.match_left[i] == j);
    }
}

inline void deep_path_check() {
    const int n = 250000;
    HopcroftKarp hk(n, n);
    for (int i = 1; i < n; ++i) hk.add_edge(i, i - 1);
    int size = hk.max_matching();
    assert(size == n - 1);
    for (int i = 0; i < n; ++i) hk.add_edge(i, i);
    size = hk.max_matching();
    assert(size == n);
    for (int i = 0; i < n; ++i)
        assert(hk.match_left[i] == i && hk.match_right[i] == i);
}

int main() {
    competing_paths_check();
    deep_path_check();
    repeated_matching_check();
    mixed_path_lengths_check();
    residual_paths_check();
    int n = 2000;
    HopcroftKarp hk(n, n);
    for (int i = 0; i + 1 < n; ++i) {
        hk.add_edge(i, i);
        hk.add_edge(i, i + 1);
        hk.add_edge(i, i);
    }
    hk.add_edge(n - 1, 0);
    int size = hk.max_matching();
    assert(size == n);
    for (int i = 0; i < n; ++i) assert(hk.match_left[i] == (i + 1) % n);
    size = hk.max_matching();
    assert(size == n);
    auto [left, right] = hk.minimum_vertex_cover();
    assert(int(left.size() + right.size()) == n);
}
