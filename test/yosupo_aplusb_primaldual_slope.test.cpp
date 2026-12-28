#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> inline constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../util/basic/fastio.cpp"
#include "../flow/min_cost_flow/primaldual.cpp"

inline vector<long long> unit_costs(int n, const vector<array<int, 4>>& input, int limit) {
    struct Edge { int u, v, cap; long long cost; };
    vector<Edge> edges;
    for (auto [u, v, cap, cost] : input) {
        edges.push_back({u, v, cap, cost});
        edges.push_back({v, u, 0, -1LL * cost});
    }
    vector<long long> result{0}, dist(n);
    vector<int> path(n);
    while (int(result.size()) <= limit) {
        fill(dist.begin(), dist.end(), INF<long long>);
        dist[0] = 0;
        for (int k = 1; k < n; ++k) {
            bool changed = false;
            for (int i = 0; i < int(edges.size()); ++i) {
                auto [u, v, cap, cost] = edges[i];
                if (cap && dist[u] != INF<long long> && dist[u] + cost < dist[v]) {
                    dist[v] = dist[u] + cost;
                    path[v] = i;
                    changed = true;
                }
            }
            if (!changed) break;
        }
        if (dist.back() == INF<long long>) break;
        result.push_back(result.back() + dist.back());
        for (int v = n - 1; v; v = edges[path[v]].u) {
            --edges[path[v]].cap;
            ++edges[path[v] ^ 1].cap;
        }
    }
    return result;
}

template<class C>
inline void check_edges(const PrimalDual<int, C> &mf, int n,
                        const vector<array<int, 4>> &input, int amount, long long cost) {
    auto edges = mf.edges();
    assert(edges.size() == input.size());
    vector<int> balance(n);
    long long total = 0;
    for(int id = 0; id < int(input.size()); ++id) {
        auto [u, v, cap, c] = input[id];
        auto e = mf.get_edge(id);
        assert(e.from == u && e.to == v && e.capacity == cap && e.cost == c);
        assert(edges[id].from == u && edges[id].to == v);
        assert(edges[id].capacity == cap && edges[id].cost == c && edges[id].flow == e.flow);
        assert(0 <= e.flow && e.flow <= cap);
        balance[u] += e.flow;
        balance[v] -= e.flow;
        total += (long long)e.flow * e.cost;
    }
    assert(total == cost);
    for(int v = 0; v < n; ++v)
        assert(balance[v] == (v == 0 ? amount : v == n - 1 ? -amount : 0));
}

template<class C = long long>
inline void check(int n, const vector<array<int, 4>>& edges) {
    int total = 0;
    for (auto e : edges) total += e[2];
    vector<long long> best(total + 1, INF<long long>);
    vector<int> balance(n);
    auto enumerate = [&](auto&& self, int i, long long cost) -> void {
        if (i == (int)edges.size()) {
            for (int v = 1; v < n - 1; ++v) if (balance[v]) return;
            if (balance[0] < 0 || balance[0] != -balance[n - 1]) return;
            best[balance[0]] = min(best[balance[0]], cost);
            return;
        }
        auto [u, v, cap, c] = edges[i];
        for (int f = 0; f <= cap; ++f) {
            balance[u] += f;
            balance[v] -= f;
            self(self, i + 1, cost + (long long)f * c);
            balance[u] -= f;
            balance[v] += f;
        }
    };
    enumerate(enumerate, 0, 0);
    int maximum = total;
    while (best[maximum] == INF<long long>) --maximum;
    auto by_unit = unit_costs(n, edges, maximum + 1);
    assert(int(by_unit.size()) == maximum + 1 && equal(by_unit.begin(), by_unit.end(), best.begin()));
    PrimalDual<int, C> graph(n);
    for (int id = 0; id < int(edges.size()); ++id) {
        auto [u, v, cap, cost] = edges[id];
        int added = graph.add_edge(u, v, cap, cost);
        assert(added == id);
    }
    check_edges(graph, n, edges, 0, 0);
    for (int limit = 0; limit <= maximum + 2; ++limit) {
        auto mf = graph;
        auto flow_solver = graph;
        auto curve = mf.slope(0, n - 1, limit);
        int amount = min(limit, maximum);
        assert((curve.front() == pair<int, C>{0, 0}));
        assert((curve.back() == pair<int, C>{amount, C(best[amount])}));
        check_edges(mf, n, edges, amount, best[amount]);
        long long previous = 0;
        for (int i = 1; i < (int)curve.size(); ++i) {
            auto [l, c1] = curve[i - 1];
            auto [r, c2] = curve[i];
            assert(l < r);
            assert((c2 - c1) % (r - l) == 0);
            long long marginal = (c2 - c1) / (r - l);
            assert(i == 1 || previous < marginal);
            previous = marginal;
            for (int f = l; f <= r; ++f) assert(c1 + marginal * (f - l) == best[f]);
        }
        auto result = flow_solver.flow(0, n - 1, limit);
        assert(result == curve.back());
        check_edges(flow_solver, n, edges, result.first, result.second);
        for (int v = 0; v < n; ++v) for (int i = 0; i < (int)mf.G[v].size(); ++i) {
            auto e = mf.G[v][i];
            auto rev = mf.G[e.to][e.rev];
            assert(rev.to == v && rev.rev == i && e.cap >= 0);
            assert(e.cap + rev.cap == graph.G[v][i].cap + graph.G[e.to][e.rev].cap);
            if (e.cap) assert(e.cost + mf.potential[v] - mf.potential[e.to] >= 0);
        }
    }
    auto unlimited = graph;
    auto result = unlimited.flow(0, n - 1);
    auto curve = graph.slope(0, n - 1);
    assert((result == pair<int, C>{maximum, C(best[maximum])}));
    assert(result == curve.back());
    check_edges(unlimited, n, edges, result.first, result.second);
}

template<class C>
inline void check_limits() {
    constexpr C hi = numeric_limits<C>::max(), lo = numeric_limits<C>::lowest();
    PrimalDual<int, C> parallel(4);
    parallel.add_edge(0, 1, 1, -hi);
    parallel.add_edge(0, 1, 1, hi);
    parallel.add_edge(2, 3, 1, hi);
    for (int i = 0; i < 16; ++i) parallel.add_edge(0, 1, 0, 1);
    auto curve = parallel.slope(0, 1, 2);
    assert((curve == vector<pair<int, C>>{{0, 0}, {1, -hi}, {2, 0}}));
    auto independent = parallel.flow(2, 3, 1);
    assert((independent == pair<int, C>{1, hi}));
    auto undo = parallel.flow(1, 0, 2);
    assert((undo == pair<int, C>{2, 0}));

    PrimalDual<int, C> chain(3);
    chain.add_edge(0, 1, 1, -hi);
    chain.add_edge(1, 2, 1, -1);
    auto minimum = chain.flow(0, 2, 1);
    assert((minimum == pair<int, C>{1, lo}));

    PrimalDual<int, C> added(4);
    added.add_edge(0, 1, 1, 10);
    auto first = added.flow(0, 1, 1);
    added.add_edge(0, 3, 1, 10);
    added.add_edge(0, 2, 1, 1);
    added.add_edge(2, 3, 1, 0);
    auto second = added.flow(0, 3, 1);
    assert(first.second == 10 && second.second == 1);
}

int main() {
    check_limits<int>();
    check_limits<long long>();
#if defined(__SIZEOF_INT128__)
    check_limits<__int128_t>();
#endif
    for (int n : {31, 32, 33, 65}) {
        int t = 2 * n + 1;
        PrimalDual<int, long long> graph(t + 1);
        for (int i = 0; i < n; ++i) {
            graph.add_edge(0, 1 + i, 1, 0);
            graph.add_edge(1 + n + i, t, 1, 0);
            for (int j = n - 1; j >= 0; --j)
                graph.add_edge(1 + i, 1 + n + j, 1, i / 3 + j / 5 - 12);
        }
        vector<pair<int, long long>> expected{{0, 0}};
        long long cost = 0;
        for (int i = 0; i < n; ++i) {
            cost += i / 3 + i / 5 - 12;
            if (i % 3 && i % 5) expected.pop_back();
            expected.emplace_back(i + 1, cost);
        }
        auto curve = graph.slope(0, t);
        assert(curve == expected);
    }
    for (int cost : {INF<int> - 600000000, 600000000}) {
        check<int>(2, {{0, 1, 1, -600000000}, {0, 1, 1, cost}});
        check<int>(4, {{0, 1, 1, -600000000}, {0, 1, 1, cost},
                       {1, 3, 2, 0}, {2, 3, 1, -600000000}});
    }
    check(2, {});
    check(5, {{0, 1, 1, 9}, {0, 2, 1, 0}, {0, 3, 1, 0}, {2, 1, 1, 0},
              {1, 4, 2, 0}, {3, 4, 1, 1}});
    check(2, {{0, 0, 2, 0}, {0, 1, 2, 0}, {0, 1, 2, 0}, {0, 1, 1, 3}});
    check(5, {{0, 4, 1, 1}, {0, 1, 1, 1}, {1, 2, 1, 0}, {2, 4, 1, 0},
              {0, 2, 1, 100}, {3, 2, 1, 0}});
    check(6, {{0, 1, 1, 0}, {0, 2, 1, 0}, {1, 3, 1, 1}, {1, 4, 1, 2},
              {2, 3, 1, 2}, {2, 4, 1, 100}, {3, 5, 1, 0}, {4, 5, 1, 0}});
    check(2, {{0, 1, 1, -1}, {0, 1, 2, -1}, {0, 1, 1, 0}, {0, 1, 1, 3},
              {1, 0, 0, -100}, {1, 1, 0, -100}});
    check(6, {{0, 5, 1, 1}, {0, 3, 1, 5}, {3, 2, 1, -12}, {2, 5, 1, 2},
              {2, 3, 1, 12}, {1, 0, 2, -15}, {4, 1, 1, -8}});
    check(6, {{0, 1, 1, 0}, {0, 2, 1, 0}, {1, 3, 1, -9}, {1, 4, 1, -8},
              {2, 3, 1, -8}, {2, 4, 1, 2}, {3, 5, 1, 0}, {4, 5, 1, 0}});
    mt19937 rng(731);
    {
        PrimalDual<int, long long> graph(4);
        for (int i = 128; i > 0; --i) graph.add_edge(0, 1, 1, i);
        graph.add_edge(1, 2, 4, 0);
        graph.add_edge(2, 3, 4, 2);
        graph.add_edge(2, 2, 1, 0);
        auto curve = graph.slope(0, 3, 5);
        vector<pair<int, long long>> expected{{0, 0}, {1, 3}, {2, 7}, {3, 12}, {4, 18}};
        assert(curve == expected);
    }
    for (int tc = 0; tc < 100; ++tc) {
        int n = 3 + rng() % 9;
        vector<array<int, 4>> input;
        PrimalDual<int, long long> graph(n);
        vector<int> label(n);
        for (auto& v : label) v = int(rng() % 41) - 20;
        for (int i = 0; i < n * 10; ++i) {
            int u = rng() % n, v = rng() % n, cap = rng() % 4;
            int cost = int(rng() % 13) + label[v] - label[u];
            input.push_back({u, v, cap, cost});
            graph.add_edge(u, v, cap, cost);
        }
        auto expected = unit_costs(n, input, 50);
        for (int limit : {1, 2, 5, 50}) {
            auto mf = graph;
            auto [amount, cost] = mf.flow(0, n - 1, limit);
            check_edges(mf, n, input, amount, cost);
            assert(amount == min(limit, int(expected.size()) - 1) && expected[amount] == cost);
        }
    }
    rng.seed(94);
    for (int tc = 0; tc < 1000; ++tc) {
        int n = 2 + rng() % 4;
        vector<array<int, 4>> edges;
        for (int i = 0; i < 7; ++i)
            edges.push_back({(int)(rng() % n), (int)(rng() % n), (int)(rng() % 3), (int)(rng() % 7)});
        check(n, edges);
        vector<int> label(n);
        for (int &x : label) x = int(rng() % 17) - 8;
        for (auto &[u, v, cap, cost] : edges) cost += label[v] - label[u];
        check(n, edges);
    }
    for (long long limit : {0LL, 1LL, 1000000000001LL, INF<long long>}) {
        PrimalDual<long long, long long> mf(2);
        mf.add_edge(0, 1, 1000000000000LL, 7);
        mf.add_edge(0, 1, 1000000000000LL, 7);
        auto flow_solver = mf;
        auto result = flow_solver.flow(0, 1, limit);
        auto curve = mf.slope(0, 1, limit);
        long long amount = min(limit, 2000000000000LL);
        vector<pair<long long, long long>> expected{{0, 0}};
        if (amount) expected.emplace_back(amount, amount * 7);
        assert(curve == expected);
        assert(result == expected.back());
        auto edges = mf.edges();
        assert(edges.size() == 2);
        assert(edges[0].flow + edges[1].flow == amount);
        for(auto e : edges) {
            assert(e.capacity == 1000000000000LL && e.cost == 7);
            assert(0 <= e.flow && e.flow <= e.capacity);
        }
    }
    PrimalDual<int, long long> capped(2);
    int capacity = INF<int> + 1;
    capped.add_edge(0, 1, capacity, 5);
    auto full = capped;
    auto implicit_limit = capped.flow(0, 1);
    auto explicit_limit = full.flow(0, 1, capacity);
    assert((implicit_limit == pair<int, long long>{INF<int>, 5LL * INF<int>}));
    assert((explicit_limit == pair<int, long long>{capacity, 5LL * capacity}));
    PrimalDual<int, long long> distances(5);
    distances.add_edge(0, 1, 1, 1);
    distances.add_edge(0, 2, 1, 100);
    distances.add_edge(1, 2, 1, 2);
    distances.add_edge(2, 3, 1, 4);
    distances.dijkstra(0);
    assert((distances.min_cost == vector<long long>{0, 1, 3, 7, INF<long long>}));
    PrimalDual<int, long long> signed_paths(5);
    signed_paths.add_edge(0, 1, 1, -10);
    signed_paths.add_edge(3, 1, 1, 2);
    signed_paths.add_edge(3, 2, 1, 3);
    signed_paths.add_edge(2, 1, 1, -7);
    signed_paths.dijkstra(3, 1);
    auto distance = [&](int v) {
        return signed_paths.min_cost[v] + signed_paths.potential[v] - signed_paths.potential[3];
    };
    assert(distance(1) == -4);
    signed_paths.add_edge(1, 4, 1, 1);
    signed_paths.dijkstra(3);
    assert(signed_paths.min_cost[0] == INF<long long>);
    assert(distance(4) == -3);
    auto signed_curve = signed_paths.slope(3, 4);
    assert((signed_curve.back() == pair<int, long long>{1, -3}));
    const int length = 50000;
    PrimalDual<int, int> chain(length + 1);
    for (int i = 1; i <= length; ++i) chain.add_edge(i, i - 1, 1, -2);
    chain.add_edge(0, length, 0, -1);
    auto chain_curve = chain.slope(length, 0);
    assert((chain_curve.back() == pair<int, int>{1, -2 * length}));
    PrimalDual<unsigned long long, long long> unsigned_capacity(2);
    unsigned_capacity.add_edge(0, 1, 1ULL << 63, -1);
    auto negative = unsigned_capacity.slope(0, 1, 1ULL << 63);
    assert(negative.back().first == 1ULL << 63 && negative.back().second == LLONG_MIN);
    PrimalDual<int, double> fractional(3);
    fractional.add_edge(2, 0, 1, -1.25);
    fractional.add_edge(0, 1, 2, -0.75);
    auto fractional_curve = fractional.slope(0, 1);
    assert((fractional_curve.back() == pair<int, double>{2, -1.5}));
    PrimalDual<int, long long> wide(4);
    long long cost = INF<long long> / 8;
    wide.add_edge(0, 3, 1, cost);
    wide.add_edge(0, 1, 1, 2 * cost);
    wide.add_edge(1, 3, 1, cost);
    wide.add_edge(2, 1, 1, 0);
    auto wide_curve = wide.slope(0, 3);
    assert((wide_curve == vector<pair<int, long long>>{{0, 0}, {1, cost}, {2, 4 * cost}}));
    for (int v = 0; v < 4; ++v) for (auto e : wide.G[v])
        if (e.cap) assert(e.cost + wide.potential[v] - wide.potential[e.to] >= 0);

    PrimalDual<int, long long> assignment(6);
    assignment.add_edge(0, 1, 1, 0);
    assignment.add_edge(0, 2, 1, 0);
    int a = assignment.add_edge(1, 3, 1, 1);
    int b = assignment.add_edge(1, 4, 1, 2);
    int c = assignment.add_edge(2, 3, 1, 2);
    int d = assignment.add_edge(2, 4, 1, 100);
    assignment.add_edge(3, 5, 1, 0);
    assignment.add_edge(4, 5, 1, 0);
    auto result = assignment.flow(0, 5, 2);
    assert((result == pair<int, long long>{2, 4}));
    assert(assignment.get_edge(a).flow == 0 && assignment.get_edge(d).flow == 0);
    assert(assignment.get_edge(b).flow == 1 && assignment.get_edge(c).flow == 1);
}
