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
    long long expected = dinic.flow(s, t);
    assert(first == expected);
    if (n <= 9) assert(first == cut_by_enumeration(n, s, t, edges));
    long long again = hlpp.max_flow(s, t);
    assert(again == 0);
    add(extra);
    long long more = hlpp.max_flow(s, t);
    expected = dinic.flow(s, t);
    assert(more == expected);
    edges.push_back(extra);
    if (n <= 9) assert(first + more == cut_by_enumeration(n, s, t, edges));
    auto compare = [&](int u, int v) {
        long long got = hlpp.max_flow(u, v);
        long long want = dinic.flow(u, v);
        assert(got == want);
    };
    compare(s, (s + 1) % n);
    compare(t, s);
    add({t, s, 3});
    compare(t, s);
    compare((s + 1) % n, (t + 1) % n);
    compare(s, t);
}

template<class T>
void check_limits() {
    T limit = numeric_limits<T>::max();
    HLPP<T> flow(5);
    for (int i = 0; i < 3; ++i) {
        flow.add_edge(0, 1, limit);
        flow.add_edge(1, 2, limit);
        flow.add_edge(2, 0, limit);
    }
    flow.add_edge(2, 3, limit);
    flow.add_edge(2, 4, limit);
    auto check_flow = [&](int s, int t, T expected) {
        T actual = flow.max_flow(s, t);
        assert(actual == expected);
    };
    check_flow(0, 3, limit);
    check_flow(0, 3, 0);
    check_flow(0, 4, limit);
    check_flow(3, 0, limit);
    check_flow(4, 0, limit);
    check_flow(0, 3, limit);
}

void check_gaps() {
    int n = 100000;
    HLPP<int> flow(n);
    for (int i = 0; i + 1 < n; ++i) flow.add_edge(i, i + 1, n - 1 - i);
    int first = flow.max_flow(0, n - 1);
    assert(first == 1);
    flow.add_edge(1, n - 1, n);
    int more = flow.max_flow(0, n - 1);
    assert(more == n - 2);
    int back = flow.max_flow(n - 1, 0);
    assert(back == n - 1);
}

int main() {
    check(2, 0, 1, {}, {0, 1, 7});
    check(3, 1, 0, {{1, 1, 2}, {1, 0, 0}}, {2, 2, 3});
    check_limits<int>();
    check_limits<unsigned>();
    check_limits<long long>();
    check_limits<unsigned long long>();
    check_gaps();
    check(5, 0, 4, {{0, 1, 6}, {0, 1, 4}, {1, 2, 3}, {2, 1, 1}, {1, 1, 8}}, {2, 4, 10});
    check(4, 0, 3, {{0, 1, 3}, {1, 3, 1}, {0, 2, 2}, {2, 1, 3}, {3, 0, 4}}, {1, 3, 4});
    HLPP<unsigned long long> wide(4);
    wide.add_edge(0, 1, ULLONG_MAX);
    wide.add_edge(0, 1, ULLONG_MAX);
    wide.add_edge(1, 3, ULLONG_MAX);
    wide.add_edge(1, 2, ULLONG_MAX);
    auto first = wide.max_flow(0, 3);
    auto again = wide.max_flow(0, 3);
    assert(first == ULLONG_MAX && again == 0);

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
