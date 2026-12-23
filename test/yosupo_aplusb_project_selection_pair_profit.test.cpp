#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../util/basic/fastio.cpp"
#include "../flow/min_cut/project_selection_problem.cpp"

template<class Score>
void check(ProjectSelectionProblem<ll> &psp, int n, Score score, int fixed = -1) {
    ll best = LLONG_MIN;
    int smallest = (1 << n) - 1;
    for (int mask = 0; mask < (1 << n); ++mask) {
        if (fixed != -1 && mask != fixed) continue;
        ll value = score(mask);
        if (value > best) smallest = mask;
        if (value == best) smallest &= mask;
        best = max(best, value);
    }
    for (int repeat = 0; repeat < 2; ++repeat) {
        auto value = psp.solve();
        assert(value == best);
        const auto &selected = psp.get_selected();
        int mask = 0;
        for (int i = 0; i < n; ++i) mask |= selected[i] << i;
        assert(mask == smallest);
        assert(score(mask) == best);
    }
}

void check_paths() {
    for (int a = 1; a <= 4; ++a) for (int b = 1; b <= 4; ++b) {
        for (int x = -5; x <= 5; ++x) for (int endpoints = 0; endpoints < 4; ++endpoints) {
            int left = endpoints >> 1, right = endpoints & 1;
            ProjectSelectionProblem<int> p(3);
            p.add_true_profit(0, x);
            p.add_penalty(1, 0, a);
            p.add_penalty(0, 2, b);
            if (left) p.force_true(1);
            else p.force_false(1);
            if (right) p.force_true(2);
            else p.force_false(2);
            int off = -a * left, on = x - b * (1 - right);
            int result = p.solve();
            assert(result == max(off, on));
            assert(p.get_selected() == vector<int>({on > off, left, right}));
        }
    }

    int n = 100000;
    ProjectSelectionProblem<ll> path(n);
    path.add_true_profit(0, 12);
    path.add_true_profit(n - 1, -8);
    for (int i = 1; i < n; ++i) {
        path.add_penalty(i - 1, i, 3);
        path.add_penalty(i - 1, i, 7);
    }
    ll result = path.solve();
    assert(result == 4 && path.get_selected() == vector<int>(n, 1));
    path.force_false(n - 1);
    result = path.solve();
    vector<int> expected(n);
    expected[0] = 1;
    assert(result == 2 && path.get_selected() == expected);
}

void check_rerouting() {
    const int cost[3][3] = {{6, 6, 1}, {6, 1, 1}, {1, 1, 6}};
    for (int x : {2, 5, 6, 7, 17, 18, 19}) {
        ProjectSelectionProblem<ll> psp(6);
        array<ll, 6> weight{x, 6, 6, -6, -6, -6};
        for (int v = 0; v < 6; ++v) psp.add_true_profit(v, weight[v]);
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
            psp.add_penalty(i, j + 3, cost[i][j]);
        check(psp, 6, [&](int mask) {
            ll score = 0;
            for (int v = 0; v < 6; ++v) if (mask >> v & 1) score += weight[v];
            for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
                if ((mask >> i & 1) && !(mask >> (j + 3) & 1)) score -= cost[i][j];
            return score;
        });
    }
}

void self_check() {
    for (ll a = -2; a <= 2; ++a) for (ll b = -2; b <= 2; ++b)
    for (ll c = -2; c <= 2; ++c) for (ll d = -2; d <= 2; ++d) {
        if (a + d < b + c) continue;
        array<ll, 4> table{a, b, c, d};
        for (int fixed = -1; fixed < 4; ++fixed) {
            ProjectSelectionProblem<ll> psp(2);
            psp.add_pair_profit(0, 1, a, b, c, d);
            if (fixed != -1) for (int v = 0; v < 2; ++v) {
                if ((fixed >> v) & 1) psp.force_true(v);
                else psp.force_false(v);
            }
            check(psp, 2, [&](int mask) { return table[2 * (mask & 1) + ((mask >> 1) & 1)]; }, fixed);
        }
        ProjectSelectionProblem<ll> same(1);
        same.add_pair_profit(0, 0, a, b, c, d);
        check(same, 1, [&](int mask) { return mask ? d : a; });
    }
    ProjectSelectionProblem<ll> empty;
    empty.add_all_true_profit({}, 3);
    empty.add_all_false_profit({}, 5);
    assert(empty.size() == 0);
    check(empty, 0, [](int) { return 8LL; });

    ProjectSelectionProblem<ll> chain(3);
    chain.add_true_profit(0, -7);
    chain.force_true(0);
    chain.add_if_then(0, 1);
    chain.add_if_then(1, 2);
    auto value = chain.solve();
    assert(value == -7 && chain.get_selected() == vector<int>({1, 1, 1}));
    chain.force_false(2);
    value = chain.solve();
    assert(value == -INF<ll> && chain.get_selected().empty());

    for (ll optimum : {-INF<ll> - 1, -INF<ll> + 1}) {
        ProjectSelectionProblem<ll> boundary(1);
        boundary.add_true_profit(0, optimum);
        boundary.add_false_profit(0, optimum);
        check(boundary, 1, [&](int) { return optimum; });
        boundary.force_true(0);
        check(boundary, 1, [&](int) { return optimum; }, 1);
        boundary.force_false(0);
        auto failed = boundary.solve();
        assert(failed == -INF<ll> && boundary.get_selected().empty());
    }
    ProjectSelectionProblem<ll> large_cut(1);
    large_cut.add_true_profit(0, 1 - INF<ll>);
    large_cut.force_true(0);
    check(large_cut, 1, [](int mask) { return mask ? 1 - INF<ll> : 0LL; }, 1);

    ProjectSelectionProblem<ll> extreme(3);
    extreme.add_true_profit(0, 7);
    extreme.add_true_profit(2, LLONG_MIN);
    extreme.add_penalty(0, 1, LLONG_MAX);
    extreme.add_penalty(1, 2, LLONG_MAX);
    value = extreme.solve();
    assert(value == 0 && extreme.get_selected() == vector<int>(3, 0));
    extreme.force_true(0);
    value = extreme.solve();
    assert(value == -INF<ll> && extreme.get_selected().empty());

    mt19937 rng(66), group_rng(540);
    for (int tc = 0; tc < 10000; ++tc) {
        int n = 1 + rng() % 6;
        ProjectSelectionProblem<ll> psp(n);
        vector<ll> yes(n), no(n);
        for (int i = 0; i < n; ++i) {
            yes[i] = int(rng() % 11) - 5;
            no[i] = int(rng() % 11) - 5;
            psp.add_true_profit(i, yes[i]);
            psp.add_false_profit(i, no[i]);
        }
        vector<tuple<int, int, array<ll, 4>>> terms;
        vector<ll> group_score(1 << n);
        auto score = [&](int mask) {
            ll sum = group_score[mask];
            for (int i = 0; i < n; ++i) sum += (mask >> i) & 1 ? yes[i] : no[i];
            for (auto [u, v, p] : terms) sum += p[2 * ((mask >> u) & 1) + ((mask >> v) & 1)];
            return sum;
        };
        for (int i = 0; i < 8; ++i) {
            int u = rng() % n, v = rng() % n;
            array<ll, 4> p;
            for (auto &x : p) x = int(rng() % 11) - 5;
            p[3] = max(p[3], p[1] + p[2] - p[0]);
            psp.add_pair_profit(u, v, p[0], p[1], p[2], p[3]);
            terms.emplace_back(u, v, p);
            if (i == 3 || i == 7) check(psp, n, score);
        }
        for (int i = 0; i < 8; ++i) {
            vector<int> vs(group_rng() % (n + 3));
            int members = 0;
            for (int &v : vs) {
                v = group_rng() % n;
                members |= 1 << v;
            }
            ll profit = group_rng() % 6;
            bool all_true = group_rng() % 2;
            int before = psp.size();
            if (all_true) psp.add_all_true_profit(vs, profit);
            else psp.add_all_false_profit(vs, profit);
            assert(psp.size() == before + (profit > 0 && vs.size() > 1));
            for (int mask = 0; mask < (1 << n); ++mask)
                if ((mask & members) == (all_true ? members : 0)) group_score[mask] += profit;
        }
        check(psp, n, score);
        auto mixed = psp;
        vector<char> valid(1 << n, true);
        for (int i = 0; i < 6; ++i) {
            int u = rng() % n, v = rng() % n, type = rng() % 3;
            if (type == 0) mixed.force_true(u);
            if (type == 1) mixed.force_false(u);
            if (type == 2) mixed.add_if_then(u, v);
            for (int mask = 0; mask < (1 << n); ++mask) {
                bool x = mask >> u & 1, y = mask >> v & 1;
                valid[mask] &= type == 0 ? x : type == 1 ? !x : !x || y;
            }
        }
        optional<ll> best;
        int smallest = (1 << n) - 1;
        for (int mask = 0; mask < (1 << n); ++mask) {
            if (!valid[mask]) continue;
            ll current = score(mask);
            if (!best || current > *best) {
                best = current;
                smallest = mask;
            } else if (current == *best) smallest &= mask;
        }
        auto result = mixed.solve();
        assert(result == best.value_or(-INF<ll>));
        const auto &selected = mixed.get_selected();
        if (!best) {
            assert(selected.empty());
        } else {
            assert(int(selected.size()) == mixed.size());
            int mask = 0;
            for (int i = 0; i < n; ++i) mask |= selected[i] << i;
            assert(mask == smallest);
            assert(valid[mask] && score(mask) == *best);
        }
        if (tc >= 100) continue;
        for (int fixed = 0; fixed < (1 << n); ++fixed) {
            auto constrained = psp;
            for (int v = 0; v < n; ++v) {
                if (fixed >> v & 1) constrained.force_true(v);
                else constrained.force_false(v);
            }
            check(constrained, n, score, fixed);
        }
    }
}

int main() {
    check_paths();
    check_rerouting();
    self_check();
}
