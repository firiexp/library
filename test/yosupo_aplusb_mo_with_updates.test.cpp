#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/offline/mo_with_updates.cpp"

struct Moves {
    int apply_inside = 0, apply_outside = 0, undo_inside = 0, undo_outside = 0;
};

Moves check(const vector<int> &initial, const vector<pair<int, int>> &updates,
            const vector<MoUpdateQuery> &queries, int width, mt19937 &rng) {
    if (queries.empty()) {
        auto unexpected = [](auto...) { assert(false); };
        mo_with_updates_solve((int)initial.size(), queries, unexpected, unexpected,
                              unexpected, unexpected, unexpected, unexpected, unexpected, width);
        mo_with_updates_solve((int)initial.size(), queries, unexpected, unexpected,
                              unexpected, unexpected, unexpected);
        return {};
    }
    vector<vector<int>> history{initial};
    vector<int> before;
    for (auto [pos, value] : updates) {
        before.push_back(history.back()[pos]);
        auto next = history.back();
        next[pos] = value;
        history.push_back(std::move(next));
    }
    auto shuffled = queries;
    shuffle(shuffled.begin(), shuffled.end(), rng);
    vector<int> a = initial, seen(queries.size());
    array<int, 8> freq{};
    int l = 0, r = 0, t = 0;
    Moves moves;
    auto assign = [&](int k, int left, int right, int from, int to) {
        int pos = updates[k].first;
        assert(left == l && right == r && a[pos] == from);
        if (l <= pos && pos < r) {
            --freq[from];
            ++freq[to];
        }
        a[pos] = to;
        return l <= pos && pos < r;
    };
    auto apply = [&](int k, int left, int right) {
        assert(k == t && k < (int)updates.size());
        ++t;
        if (assign(k, left, right, before[k], updates[k].second)) ++moves.apply_inside;
        else ++moves.apply_outside;
    };
    auto undo = [&](int k, int left, int right) {
        --t;
        assert(k == t && k >= 0);
        if (assign(k, left, right, updates[k].second, before[k])) ++moves.undo_inside;
        else ++moves.undo_outside;
    };
    auto add_left = [&](int i) {
        assert(i == l - 1);
        --l;
        ++freq[a[i]];
    };
    auto add_right = [&](int i) {
        assert(i == r);
        ++r;
        ++freq[a[i]];
    };
    auto erase_left = [&](int i) {
        assert(i == l && l < r);
        ++l;
        --freq[a[i]];
    };
    auto erase_right = [&](int i) {
        assert(i == r - 1 && l < r);
        --r;
        --freq[a[i]];
    };
    auto output = [&](int no) {
        int id = -1 - no;
        assert(0 <= id && id < (int)queries.size());
        const auto &q = queries[id];
        assert(q.no == no && q.l == l && q.r == r && q.t == t);
        assert(a == history[t]);
        array<int, 8> expected{};
        for (int i = q.l; i < q.r; ++i) ++expected[history[q.t][i]];
        assert(freq == expected);
        ++seen[id];
    };
    mo_with_updates_solve((int)a.size(), shuffled, add_left, add_right, erase_left, erase_right,
                          apply, undo, output, width);
    for (int count : seen) assert(count == 1);
    return moves;
}

void check_symmetric() {
    const vector<int> initial{3, 0, -2, 5, 9, 4};
    const vector<pair<int, int>> updates{ {1, 7}, {5, -3}, {1, 2}, {0, 6} };
    const vector<MoUpdateQuery> queries{
        {2, 4, 0, 0}, {0, 3, 4, 1}, {3, 6, 1, 2}, {1, 6, 2, 3}, {6, 6, 4, 4}
    };
    vector<int> expected(queries.size());
    for (const auto &q : queries) {
        auto a = initial;
        for (int k = 0; k < q.t; ++k) a[updates[k].first] = updates[k].second;
        expected[q.no] = accumulate(a.begin() + q.l, a.begin() + q.r, 0);
    }
    auto a = initial;
    auto changes = updates;
    int sum = 0, time = 0, undos = 0, added = 0, erased = 0;
    auto adjust = [&](int sign, int &calls) {
        return [&, sign, local = 0](int i) mutable {
            ++calls;
            ++local;
            assert(calls == local);
            sum += sign * a[i];
        };
    };
    auto change = [&](int k, int l, int r) {
        auto &[pos, value] = changes[k];
        if (l <= pos && pos < r) sum += value - a[pos];
        swap(a[pos], value);
    };
    auto apply = [&](int k, int l, int r) {
        assert(k == time);
        ++time;
        change(k, l, r);
    };
    auto undo = [&](int k, int l, int r) {
        --time;
        ++undos;
        assert(k == time);
        change(k, l, r);
    };
    vector<int> answers(queries.size()), seen(queries.size());
    mo_with_updates_solve(a.size(), queries, adjust(1, added), adjust(-1, erased), apply, undo,
                          [&](int no) {
                              assert(queries[no].t == time);
                              answers[no] = sum;
                              ++seen[no];
                          }, 2);
    assert(undos > 0 && answers == expected);
    for (int count : seen) assert(count == 1);
}

void check_order() {
    mt19937 rng(748);
    vector<MoUpdateQuery> qs;
    for (int i = 0; i < 31; ++i) {
        int m = 1 << i;
        qs.emplace_back(0, m, INT_MAX - m, qs.size());
        qs.emplace_back(m, INT_MAX, m, qs.size());
        qs.emplace_back(INT_MAX, INT_MAX, INT_MAX, qs.size());
    }
    qs.emplace_back(0, 0, 0, qs.size());
    shuffle(qs.begin(), qs.end(), rng);
    for (int w : {0, 1, INT_MAX}) {
        auto ordered = mo_update_detail::order(INT_MAX, qs, w);
        if (w) {
            auto expected = qs;
            auto key = [&](MoUpdateQuery q) {
                int a = q.l / w, b = q.r / w;
                return tuple{a, (a & 1) ? b : -b, (a ^ b) & 1 ? -q.t : q.t};
            };
            stable_sort(expected.begin(), expected.end(), [&](auto a, auto b) { return key(a) < key(b); });
            for (size_t i = 0; i < qs.size(); ++i) assert(ordered[i].no == expected[i].no);
        }
        auto by_id = [](auto a, auto b) { return a.no < b.no; };
        sort(ordered.begin(), ordered.end(), by_id);
        assert(ordered.size() == qs.size());
        for (auto q : qs) {
            auto p = ordered[q.no];
            assert(tie(p.l, p.r, p.t, p.no) == tie(q.l, q.r, q.t, q.no));
        }
    }
}

int main() {
    check_order();
    check_symmetric();
    mt19937 rng(551);
    check({}, {}, {}, 0, rng);
    check({}, {}, {{0, 0, 0, -1}}, 0, rng);
    check({2}, {{0, 4}}, {}, 0, rng);
    check({2, 3}, {}, {{0, 0, 0, -1}, {0, 2, 0, -2}, {2, 2, 0, -3}}, 0, rng);
    Moves moves = check({0, 1, 2, 3}, {{0, 4}, {3, 5}, {0, 6}, {0, 6}},
                        {{0, 3, 0, -1}, {0, 3, 4, -2}, {1, 4, 4, -3}}, 1, rng);
    assert(moves.apply_inside && moves.apply_outside && moves.undo_inside && moves.undo_outside);

    for (int t : {0, 1, 4, 5, 6, 44, 45, 46, 1024}) {
        vector<int> a(45);
        vector<pair<int, int>> changes;
        for (int i = 0; i < t; ++i) changes.emplace_back(rng() % 45, rng() % 8);
        vector<MoUpdateQuery> qs;
        for (int i = 0; i < 200; ++i) {
            int x = rng() % 46, y = rng() % 46;
            qs.emplace_back(min(x, y), max(x, y), i % 2 ? t : rng() % (t + 1), -1 - i);
        }
        check(a, changes, qs, 0, rng);
    }
    for (int trial = 0; trial < 2000; ++trial) {
        int n = rng() % 33, u = n ? rng() % 33 : 0, q = rng() % 41;
        vector<int> initial(n);
        for (int &x : initial) x = rng() % 8;
        vector<pair<int, int>> updates;
        for (int i = 0; i < u; ++i) updates.emplace_back(rng() % n, rng() % 8);
        vector<MoUpdateQuery> queries;
        for (int i = 0; i < q; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            queries.emplace_back(l, r, rng() % (u + 1), -1 - i);
        }
        const int widths[] = {0, -1, 1, 5, INT_MAX};
        check(initial, updates, queries, widths[trial % 5], rng);
    }
}
