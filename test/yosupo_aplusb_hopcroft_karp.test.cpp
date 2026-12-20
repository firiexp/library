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

void repeated_matching_check() {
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
                for (int mask = 0; mask < (1 << r); ++mask)
                    if (possible[mask]) expected = max(expected, __builtin_popcount((unsigned)mask));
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

void mixed_path_lengths_check() {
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

int main() {
    repeated_matching_check();
    mixed_path_lengths_check();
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
