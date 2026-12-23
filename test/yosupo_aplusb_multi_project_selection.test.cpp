#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../flow/min_cut/multi_project_selection.cpp"

using Wide = __int128_t;
using Table = vector<vector<long long>>;

template<class Cost, class Evaluate>
void check(const MultiProjectSelection<Cost>& problem, const vector<int>& counts, Evaluate evaluate) {
    optional<Wide> best;
    vector<int> labels(counts.size());
    auto enumerate = [&](auto&& self, int v) -> void {
        if (v == int(counts.size())) {
            auto cost = evaluate(labels);
            if (cost && (!best || *cost < *best)) best = cost;
            return;
        }
        for (labels[v] = 0; labels[v] < counts[v]; ++labels[v]) self(self, v + 1);
    };
    enumerate(enumerate, 0);
    auto result = problem.solve();
    assert(bool(result) == bool(best));
    if (!best) return;
    assert(result->cost == *best && result->labels.size() == counts.size());
    for (int v = 0; v < int(counts.size()); ++v)
        assert(0 <= result->labels[v] && result->labels[v] < counts[v]);
    assert(evaluate(result->labels) == best);
}

void check_rectangular_table() {
    Table table{{5, -3, 7, -4}, {13, 3, 8, -7}, {12, 2, 3, -15}};
    MultiProjectSelection problem({3, 4});
    problem.add_pair_cost(0, 1, table);
    for (int a = 0; a < 3; ++a) for (int b = 0; b < 4; ++b) {
        auto fixed = problem;
        for (int i = 0; i < 3; ++i) if (i != a) fixed.forbid(0, i);
        for (int i = 0; i < 4; ++i) if (i != b) fixed.forbid(1, i);
        check(fixed, {3, 4}, [&](const auto& x) -> optional<Wide> {
            if (x[0] != a || x[1] != b) return nullopt;
            return table[x[0]][x[1]];
        });
    }
}

void check_constraints() {
    MultiProjectSelection problem({4, 2});
    problem.add_abs_diff(0, 1);
    problem.forbid(0, 1);
    problem.forbid(1, 0);
    for (int offset : {INT_MIN, -3, -2, -1, 0, 1, 2, 3, INT_MAX}) {
        auto bounded = problem;
        bounded.add_leq(1, 0, offset);
        auto evaluate = [&](const auto& x) -> optional<Wide> {
            if (x[0] == 1 || x[1] == 0 || x[1] > Wide(x[0]) + offset) return nullopt;
            return abs(x[0] - x[1]);
        };
        check(bounded, {4, 2}, evaluate);
        bounded.add_leq(0, 1, -1);
        check(bounded, {4, 2}, [&](const auto& x) -> optional<Wide> {
            if (x[0] > x[1] - 1) return nullopt;
            return evaluate(x);
        });
    }
    MultiProjectSelection singleton({1});
    singleton.forbid(0, 0);
    check(singleton, {1}, [](const auto&) -> optional<Wide> { return nullopt; });
    MultiProjectSelection ties({3, 4});
    ties.add_abs_diff(0, 1);
    check(ties, {3, 4}, [](const auto& x) -> optional<Wide> { return abs(x[0] - x[1]); });
}

template<class Cost>
void check_cost_limits(Cost low, Cost high) {
    MultiProjectSelection<Cost> problem({2, 2});
    static_assert(is_same_v<decltype(problem.solve()->cost), Cost>);
    vector<vector<Cost>> table{{low, high}, {high, low}};
    problem.add_pair_cost(0, 1, table);
    problem.add_unary_cost(0, {high, low});
    problem.add_abs_diff(0, 1, high);
    auto evaluate = [&](const auto& x) -> Wide {
        return Wide(table[x[0]][x[1]]) + (x[0] ? low : high)
            + Wide(high) * abs(x[0] - x[1]);
    };
    check(problem, {2, 2}, [&](const auto& x) -> optional<Wide> { return evaluate(x); });
    for (int i = 0; i < 3; ++i) problem.forbid(0, 1);
    problem.forbid(1, 0);
    check(problem, {2, 2}, [&](const auto& x) -> optional<Wide> {
        if (x[0] == 1 || x[1] == 0) return nullopt;
        return evaluate(x);
    });
    problem.add_leq(1, 0);
    check(problem, {2, 2}, [](const auto&) -> optional<Wide> { return nullopt; });
}

void check_random() {
    mt19937 rng(573);
    for (int trial = 0; trial < 1000; ++trial) {
        int n = 2 + rng() % 4;
        vector<int> counts(n);
        for (int& k : counts) k = 1 + rng() % 4;
        MultiProjectSelection problem(counts);
        vector<vector<long long>> unary(n);
        for (int v = 0; v < n; ++v) {
            unary[v].resize(counts[v]);
            for (auto& value : unary[v]) value = int(rng() % 21) - 10;
            problem.add_unary_cost(v, unary[v]);
        }
        vector<tuple<int, int, Table>> pairs;
        for (int i = 0; i < n; ++i) {
            int u = rng() % n, v = rng() % n;
            Table table(counts[u], vector<long long>(counts[v]));
            for (int a = 0; a < counts[u]; ++a) for (int b = 0; b < counts[v]; ++b) {
                if (i % 2 == 0) {
                    int d = a - b + 1;
                    table[a][b] = d * d;
                } else if (a == 0 || b == 0) {
                    table[a][b] = int(rng() % 15) - 7;
                } else {
                    table[a][b] = table[a - 1][b] + table[a][b - 1] - table[a - 1][b - 1]
                                - int(rng() % 5);
                }
            }
            problem.add_pair_cost(u, v, table);
            pairs.emplace_back(u, v, std::move(table));
        }
        int weight = rng() % 5;
        problem.add_abs_diff(0, n - 1, weight);
        vector<pair<int, int>> forbidden;
        vector<tuple<int, int, int>> order;
        auto evaluate = [&](const auto& x) -> optional<Wide> {
            for (auto [v, a] : forbidden) if (x[v] == a) return nullopt;
            for (auto [u, v, c] : order) if (x[u] > x[v] + c) return nullopt;
            Wide score = weight * abs(x[0] - x[n - 1]);
            for (int v = 0; v < n; ++v) score += unary[v][x[v]];
            for (const auto& [u, v, table] : pairs) score += table[x[u]][x[v]];
            return score;
        };
        check(problem, counts, evaluate);
        for (int i = 0; i < n; ++i) {
            int u = rng() % n, v = rng() % n;
            int c = int(rng() % 5) - 2;
            int a = rng() % counts[v];
            problem.add_leq(u, v, c);
            problem.forbid(v, a);
            order.emplace_back(u, v, c);
            forbidden.emplace_back(v, a);
        }
        check(problem, counts, evaluate);
    }
}

void check_independent() {
    MultiProjectSelection<> empty({});
    auto first = empty.solve();
    assert(first && first->cost == 0 && first->labels.empty());
    MultiProjectSelection<> problem({3, 1, 4});
    problem.add_unary_cost(0, {5, 0, -10});
    problem.add_unary_cost(1, {-8});
    problem.add_unary_cost(2, {3, 4, 2, 8});
    for (int i = 0; i < 500; ++i) problem.forbid(0, 2);
    problem.forbid(2, 2);
    problem.add_abs_diff(0, 0);
    problem.add_leq(0, 0);
    problem.add_leq(2, 1, INT_MAX);
    auto result = problem.solve();
    assert(result && result->cost == -5 && result->labels == vector<int>({1, 0, 0}));
    problem.add_leq(0, 1);
    result = problem.solve();
    assert(result && result->cost == 0 && result->labels == vector<int>({0, 0, 0}));
    problem.add_leq(0, 0, INT_MIN);
    assert(!problem.solve());
}

void check_capacity_width() {
    for (Wide cost : {Wide(INT_MAX) - 1, Wide(INT_MAX), Wide(LLONG_MAX) - 1, Wide(LLONG_MAX),
                      numeric_limits<Wide>::max() - 1}) {
        MultiProjectSelection<Wide> forced({2, 2});
        forced.add_unary_cost(1, {0, cost});
        forced.add_leq(0, 1);
        forced.forbid(0, 0);
        auto result = forced.solve();
        assert(result && result->cost == cost && result->labels == vector<int>({1, 1}));
        forced.forbid(1, 1);
        assert(!forced.solve());
    }
}

int main() {
    check_independent();
    check_capacity_width();
    check_rectangular_table();
    check_constraints();
    static_assert(is_same_v<decltype(MultiProjectSelection({2}).solve()->cost), long long>);
    check_cost_limits<long long>(LLONG_MIN / 2, LLONG_MAX / 3);
    check_cost_limits<Wide>(LLONG_MIN, LLONG_MAX);
    check_cost_limits<Wide>(-(Wide(1) << 85), Wide(1) << 84);
    MultiProjectSelection<> finite({2});
    finite.add_unary_cost(0, {LLONG_MIN, LLONG_MAX});
    finite.forbid(0, 0);
    check(finite, {2}, [](const auto& x) -> optional<Wide> {
        if (x[0] == 0) return nullopt;
        return LLONG_MAX;
    });
    for (Wide base : {numeric_limits<Wide>::min(), numeric_limits<Wide>::max()}) {
        MultiProjectSelection<Wide> problem({1, 2});
        problem.add_unary_cost(0, {base});
        problem.add_unary_cost(1, {0, -1});
        problem.forbid(1, 1);
        check(problem, {1, 2}, [&](const auto& x) -> optional<Wide> {
            if (x[1] == 1) return nullopt;
            return base;
        });
    }
    const Wide capacity = numeric_limits<Wide>::max() - 1;
    MultiProjectSelection<Wide> boundary({2});
    boundary.add_unary_cost(0, {0, capacity});
    boundary.forbid(0, 0);
    check(boundary, {2}, [&](const auto& x) -> optional<Wide> {
        if (x[0] == 0) return nullopt;
        return capacity;
    });
    boundary.forbid(0, 1);
    check(boundary, {2}, [](const auto&) -> optional<Wide> { return nullopt; });
    check_random();
}
