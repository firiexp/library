#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

template<class T> constexpr T INF = numeric_limits<T>::max();

#include "../flow/max_flow/dinic.cpp"
#include "../flow/max_flow/hlpp.cpp"

using Arc = tuple<int, int, long long>;

long long cut_by_enumeration(int n, int s, int t, const vector<Arc>& edges) {
    long long best = LLONG_MAX;
    for (int mask = 0; mask < (1 << n); ++mask) {
        if (!(mask >> s & 1) || (mask >> t & 1)) continue;
        long long capacity = 0;
        for (auto [u, v, c] : edges)
            if ((mask >> u & 1) && !(mask >> v & 1)) capacity += c;
        best = min(best, capacity);
    }
    return best;
}

void check(int n, int s, int t, vector<Arc> edges, Arc extra) {
    HLPP<long long> hlpp(n);
    Dinic<long long, true> dinic(n);
    auto add = [&](Arc edge) {
        auto [u, v, c] = edge;
        hlpp.add_edge(u, v, c);
        dinic.add_edge(u, v, c);
    };
    for (auto e : edges) add(e);
    long long first = hlpp.max_flow(s, t);
    assert(first == dinic.flow(s, t));
    if (n <= 9) assert(first == cut_by_enumeration(n, s, t, edges));
    assert(hlpp.max_flow(s, t) == 0);
    add(extra);
    long long more = hlpp.max_flow(s, t);
    assert(more == dinic.flow(s, t));
    edges.push_back(extra);
    if (n <= 9) assert(first + more == cut_by_enumeration(n, s, t, edges));
}

int main() {
    check(5, 0, 4, {{0, 1, 6}, {0, 1, 4}, {1, 2, 3}, {2, 1, 1}, {1, 1, 8}}, {2, 4, 10});
    check(4, 0, 3, {{0, 1, 3}, {1, 3, 1}, {0, 2, 2}, {2, 1, 3}, {3, 0, 4}}, {1, 3, 4});
    HLPP<unsigned long long> wide(4);
    wide.add_edge(0, 1, ULLONG_MAX);
    wide.add_edge(0, 1, ULLONG_MAX);
    wide.add_edge(1, 3, ULLONG_MAX);
    wide.add_edge(1, 2, ULLONG_MAX);
    assert(wide.max_flow(0, 3) == ULLONG_MAX);
    assert(wide.max_flow(0, 3) == 0);

    mt19937 rng(743);
    for (int iter = 0; iter < 1500; ++iter) {
        int n = 2 + rng() % 8;
        int s = rng() % n, t = (s + 1 + rng() % (n - 1)) % n;
        int m = rng() % (2 * n * n + 1);
        vector<Arc> edges;
        for (int i = 0; i < m; ++i) edges.emplace_back(rng() % n, rng() % n, rng() % 12);
        check(n, s, t, move(edges), {rng() % n, rng() % n, rng() % 12});
    }
    for (int iter = 0; iter < 28; ++iter) {
        int n = 50 + rng() % 101;
        vector<Arc> edges;
        for (int u = 0; u < n; ++u) {
            for (int v = 0; v < n; ++v) {
                if (rng() % 8 < 5) edges.emplace_back(u, v, rng() % 10000);
            }
        }
        check(n, 0, n - 1, move(edges), {0, n - 1, 100});
    }
}
