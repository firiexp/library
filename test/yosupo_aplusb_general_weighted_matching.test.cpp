#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../graph/matching/general_weighted_matching.cpp"

template<class Cost = long long>
using Edges = vector<tuple<int, int, Cost>>;

#if defined(__SIZEOF_INT128__)
using Sum = __int128_t;
#else
using Sum = long long;
#endif

template<class Cost = long long>
inline void check(int n, const Edges<Cost> &edges) {
    vector<vector<optional<Cost>>> weight(n, vector<optional<Cost>>(n));
    for (auto [u, v, w] : edges) weight[u][v] = weight[v][u] = w;
    vector<Sum> dp(1 << n);
    for (int mask = 1; mask < (1 << n); ++mask) {
        int u = 0;
        while (!(mask >> u & 1)) ++u;
        int rest = mask ^ (1 << u);
        dp[mask] = dp[rest];
        for (int v = u + 1; v < n; ++v) {
            if ((rest >> v & 1) && weight[u][v]) {
                dp[mask] = max(dp[mask], *weight[u][v] + dp[rest ^ (1 << v)]);
            }
        }
    }
    auto [total, pairs] = GeneralWeightedMatching<Cost>::solve(n, edges);
    static_assert(is_same_v<decltype(total), Cost>);
    assert(total == dp.back());
    vector<bool> used(n);
    Sum sum = 0;
    for (auto [u, v] : pairs) {
        assert(0 <= u && u < v && v < n);
        assert(!used[u] && !used[v] && weight[u][v]);
        sum += *weight[u][v];
        used[u] = used[v] = true;
    }
    assert(sum == total);
}

int main() {
    static_assert(is_same_v<decltype(GeneralWeightedMatching<>::solve(0, Edges<>{}).first), long long>);
    check(0, {});
    check(4, {{0, 1, 4}, {1, 2, 10}, {2, 3, 4}});
    check(7, {{0, 1, 3}, {1, 2, 3}, {2, 0, 3}, {3, 4, 0}, {4, 5, -2}});
    check(6, {{1, 2, 30}, {0, 1, 28}, {0, 2, 28}, {3, 4, 40},
              {2, 3, 25}, {0, 4, 25}, {4, 5, 5}});
    check(8, {{0, 3, 81}, {0, 4, 75}, {1, 2, 81}, {1, 3, 91},
              {1, 4, 87}, {1, 6, 59}, {2, 4, 92}, {3, 5, 62}});
    check(3, {{0, 1, LLONG_MAX}, {1, 2, LLONG_MAX - 1}, {0, 2, LLONG_MIN}});
    check(4, {{0, 1, LLONG_MAX - 1}, {2, 3, 1}, {0, 2, LLONG_MAX - 2}});
    for (long long w : {LLONG_MAX / 2, LLONG_MAX / 2 + 1}) {
        check(6, {{0, 1, w}, {0, 2, w}, {1, 2, w}, {1, 3, 5}, {2, 4, 8}, {4, 5, 6}});
    }
    check<int>(3, {{0, 1, INT_MAX}, {1, 2, INT_MAX - 2}, {0, 2, INT_MAX - 1}});
    check<signed char>(4, {{0, 1, 100}, {1, 2, 127}, {0, 2, -128}, {2, 3, 27}});
    for (int delta : {-1, 0, 1}) {
        long long high = UINT_MAX / 4LL + delta;
        check(7, {{0, 1, high}, {0, 2, high - 1}, {1, 2, high - 1}, {2, 3, 1},
                  {1, 4, 2}, {3, 5, 8}, {5, 6, 7}, {3, 6, 6}});
    }
    for (int kind = 0; kind < 4; ++kind) {
        Edges<> ties;
        for (int u = 0; u < 12; ++u) for (int v = 0; v < u; ++v) {
            long long w = u == 1 ? 2 : 1;
            if (kind == 1) w = u + 1;
            if (kind == 2) w = u / 3 + 1;
            if (kind == 3) w = 2 * u + v;
            ties.emplace_back(v, u, w);
        }
        check(12, ties);
        reverse(ties.begin(), ties.end());
        check(12, ties);
    }
    Edges<> sparse{{0, 1, 18}, {1, 2, 20}, {0, 2, 18}, {1, 4, 10}};
    check(15, sparse);
#if defined(__SIZEOF_INT128__)
    const Sum large = numeric_limits<Sum>::max();
    check<Sum>(4, {{0, 1, large - 1}, {2, 3, 1}, {0, 2, large - 2},
                   {1, 2, large}, {0, 3, numeric_limits<Sum>::min()}});
    check<Sum>(6, {{0, 1, LLONG_MAX}, {2, 3, LLONG_MAX}, {4, 5, LLONG_MAX - 1},
                   {1, 3, LLONG_MAX - 2}, {0, 2, LLONG_MIN}});
#endif

    for (int graph = 0; graph < 729; ++graph) {
        Edges<> edges;
        int code = graph;
        for (int u = 0; u < 4; ++u) for (int v = u + 1; v < 4; ++v) {
            if (code % 3) edges.emplace_back(u, v, code % 3);
            code /= 3;
        }
        check(4, edges);
    }

    mt19937_64 rng(552);
    for (int it = 0; it < 3000; ++it) {
        int n = 1 + rng() % 13, density = rng() % 101;
        Edges<> edges;
#if defined(__SIZEOF_INT128__)
        Edges<Sum> wide;
#endif
        int max_pairs = max(1, n / 2);
        for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) {
            if (int(rng() % 100) >= density) continue;
            long long w = int(rng() % 11) - 3;
            if (it % 3 == 1) w = rng() % 1'000'000;
            if (it % 3 == 2) {
                int delta = rng() % 17;
                w = LLONG_MAX / max_pairs - delta;
#if defined(__SIZEOF_INT128__)
                wide.emplace_back(u, v, large / max_pairs - delta);
#endif
            }
            if (rng() % 2) edges.emplace_back(u, v, w);
            else edges.emplace_back(v, u, w);
        }
        check(n, edges);
#if defined(__SIZEOF_INT128__)
        if (it % 3 == 2) check(n, wide);
#endif
    }
}
