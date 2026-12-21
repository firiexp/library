#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
#include "../util/basic/fastio.cpp"
#include "../flow/min_cost_flow/minimum_cost_b_flow.cpp"

struct InputEdge { int from, to, lower, upper, cost; };
using Solver = MinimumCostBFlow<ll, ll>;

void check_dual(const Solver &g) {
    auto potential = g.get_potential();
    assert((int)potential.size() == g.n);
    auto flow = g.get_flows();
    for (int i = 0; i < (int)flow.size(); ++i) {
        auto e = g.get_edge(i);
        assert(e.flow == flow[i] && e.lower <= e.flow && e.flow <= e.cap);
        assert(e.residual_cap() == __int128_t(e.cap) - e.flow);
        auto reduced = e.cost + potential[e.from] - potential[e.to];
        if (e.flow < e.cap) assert(reduced >= 0);
        if (e.flow > e.lower) assert(reduced <= 0);
    }
}

void compare(Solver &g, const vector<ll> &supply, const vector<InputEdge> &edges) {
    int n = supply.size();
    ll best = LLONG_MAX;
    vector<ll> balance(n);
    auto enumerate = [&](auto &&self, int i, ll cost) -> void {
        if (i == (int)edges.size()) {
            if (balance == supply) best = min(best, cost);
            return;
        }
        auto e = edges[i];
        for (int f = e.lower; f <= e.upper; ++f) {
            balance[e.from] += f;
            balance[e.to] -= f;
            self(self, i + 1, cost + f * e.cost);
            balance[e.from] -= f;
            balance[e.to] += f;
        }
    };
    enumerate(enumerate, 0, 0);
    for (int repeat = 0; repeat < 2; ++repeat) {
        auto [ok, cost] = g.solve();
        assert(ok == (best != LLONG_MAX));
        if (ok) assert(cost == best);
        auto flow = g.get_flows();
        assert(flow.size() == edges.size());
        fill(balance.begin(), balance.end(), 0);
        ll actual = 0;
        for (int i = 0; i < (int)edges.size(); ++i) {
            auto e = edges[i];
            auto a = g.get_edge(i);
            assert(a.from == e.from && a.to == e.to && a.cost == e.cost);
            assert(a.lower == e.lower && a.cap == e.upper);
            assert(e.lower <= flow[i] && flow[i] <= e.upper);
            balance[e.from] += flow[i];
            balance[e.to] -= flow[i];
            actual += flow[i] * e.cost;
        }
        assert(actual == cost && (balance == supply) == ok);
        auto before = g.get_flows();
        check_dual(g);
        check_dual(g);
        assert(g.get_flows() == before);
    }
}

void check(const vector<ll> &supply, const vector<InputEdge> &edges) {
    Solver g(supply.size());
    for (int v = 0; v < g.n; ++v) g.add_supply(v, supply[v]);
    for (auto e : edges) g.add_edge(e.from, e.to, e.lower, e.upper, e.cost);
    compare(g, supply, edges);
}

void expect(Solver &g, __int128_t value) {
    auto result = g.solve();
    assert(result == make_pair(true, value));
    check_dual(g);
}

void extremes() {
    const ll lo = LLONG_MIN, hi = LLONG_MAX;
    Solver path(3);
    path.add_edge(0, 1, 0, 2, hi);
    path.add_edge(1, 2, 0, 2, hi);
    path.add_supply(0, 1);
    path.add_demand(2, 1);
    expect(path, 2 * __int128_t(hi));

    Solver wide(2);
    wide.add_edge(0, 1, lo, hi, lo);
    wide.add_supply(0, lo);
    wide.add_demand(1, lo);
    expect(wide, __int128_t(lo) * lo);
    assert(wide.get_edge(0).residual_cap() == ULLONG_MAX);
    for (ll x : {hi, hi, 1LL}) {
        wide.add_supply(0, x);
        wide.add_demand(1, x);
    }
    expect(wide, __int128_t(lo) * hi);
    assert(wide.get_edge(0).flow == hi);

    Solver loops(1);
    for (ll c : {lo, lo, hi, hi}) loops.add_edge(0, 0, lo, lo, c);
    expect(loops, -2 * __int128_t(lo));
    loops.add_edge(0, 0, lo, hi, hi);
    expect(loops, __int128_t(lo) * (hi - 2));
}

void self_check() {
    extremes();
    check({1, -1}, {{0, 1, 0, 1, 7}});
    check({0, 0}, {{0, 1, 0, 1, -1}, {1, 0, 0, 1, 0}});
    check({}, {});
    check({0}, {});
    check({1}, {});
    check({2, -2}, {{0, 1, 2, 2, 3}});
    check({0}, {{0, 0, -2, 1, -4}});
    check({-1, 1}, {{0, 1, -2, -1, 3}});
    check({2, -2}, {{0, 1, 0, 1, -1}});
    check({2, 1, 0, 0, -1, -2}, {{0, 2, 0, 2, -1}, {1, 2, 0, 1, -1},
         {2, 3, 0, 3, 2}, {3, 4, 0, 1, 0}, {3, 5, 0, 2, 0}, {5, 4, 0, 1, 0}});
    MinimumCostBFlow<ll, ll> g(3);
    g.add_edge(0, 1, 0, 1, 7);
    check_dual(g);
    g.add_supply(0, 1);
    g.add_demand(1, 1);
    expect(g, 7);
    g.add_edge(0, 2, 0, 1, -9);
    check_dual(g);
    expect(g, 7);
    g.add_supply(0, 1);
    check_dual(g);
    auto failed = g.solve();
    assert(!failed.first);
    check_dual(g);
    g.add_demand(2, 1);
    check_dual(g);
    expect(g, -2);
    g.add_edge(1, 0, 0, 1, -10);
    expect(g, -2);

    mt19937 random(20261002);
    for (int tc = 0; tc < 100000; ++tc) {
        int n = 1 + random() % 5, m = random() % 8;
        vector<ll> supply(n);
        vector<InputEdge> edges;
        for (int i = 0; i < m; ++i) {
            int u = random() % n, v = random() % n;
            int lower = int(random() % 5) - 2, upper = lower + random() % 4;
            edges.push_back({u, v, lower, upper, int(random() % 9) - 4});
            int f = lower + random() % (upper - lower + 1);
            supply[u] += f;
            supply[v] -= f;
        }
        if (tc % 3 == 0) {
            ++supply[random() % n];
            --supply[random() % n];
        }
        if (tc % 7 == 0) ++supply[random() % n];
        check(supply, edges);
    }
    for (int tc = 0; tc < 2000; ++tc) {
        Solver graph(4);
        vector<ll> supply(4);
        vector<InputEdge> edges;
        for (int i = 0; i < 7; ++i) {
            int u = random() % 4, v = random() % 4;
            int l = int(random() % 5) - 2, h = l + random() % 4, c = int(random() % 5) - 2;
            graph.add_edge(u, v, l, h, c);
            edges.push_back({u, v, l, h, c});
            compare(graph, supply, edges);
            int f = l + random() % (h - l + 1);
            graph.add_supply(u, f);
            graph.add_demand(v, f);
            supply[u] += f;
            supply[v] -= f;
            compare(graph, supply, edges);
        }
    }
}

int main() {
    self_check();
}
