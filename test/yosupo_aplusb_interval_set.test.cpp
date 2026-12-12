#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/interval/interval_set.cpp"

void check(const IntervalSet<int>& st, const set<int>& points) {
    vector<pair<int, int>> expected;
    for (int x : points) {
        if (expected.empty() || expected.back().second != x) expected.emplace_back(x, x + 1);
        else ++expected.back().second;
    }
    vector<pair<int, int>> actual;
    for (auto seg : st) actual.emplace_back(seg.l, seg.r);
    assert(actual == expected);
    assert(st.size() == (int)expected.size());
    assert(st.empty() == points.empty());
    assert(st.total_length() == (long long)points.size());
    for (int x = -65; x <= 65; ++x) {
        assert(st.contains(x) == bool(points.count(x)));
        int mex = x;
        while (points.count(mex)) ++mex;
        assert(st.mex(x) == mex);
    }
}

void update(IntervalSet<int>& st, set<int>& points, bool insert, int l, int r) {
    vector<pair<int, int>> expected, actual;
    auto collect = [&](int a, int b) { actual.emplace_back(a, b); };
    auto runs = [&](bool present) {
        expected.clear();
        for (int i = l; i < r; ++i) {
            if (bool(points.count(i)) != present) continue;
            if (expected.empty() || expected.back().second != i) expected.emplace_back(i, i + 1);
            else ++expected.back().second;
        }
    };
    runs(true);
    as_const(st).for_each_interval(l, r, collect);
    assert(actual == expected);
    actual.clear();
    runs(!insert);
    auto notify = [&](int a, int b) {
        assert(st.contains(a) != insert && st.total_length() == (long long)points.size());
        collect(a, b);
    };
    if (insert) {
        auto seg = st.insert(l, r, notify);
        for (int x = l; x < r; ++x) points.insert(x);
        if (l >= r) assert(seg.l == l && seg.r == l);
        else {
            int a = l, b = r;
            while (points.count(a - 1)) --a;
            while (points.count(b)) ++b;
            assert(seg.l == a && seg.r == b);
        }
    } else {
        auto length = st.erase(l, r, notify);
        int removed = 0;
        for (int x = l; x < r; ++x) removed += points.erase(x);
        assert(length == removed);
    }
    assert(actual == expected);
    int covered = 0;
    for (int x = l; x < r; ++x) covered += points.count(x);
    assert(st.covered_length(l, r) == covered);
    check(st, points);
}

int main() {
    IntervalSet<int> st;
    set<int> points;
    const vector<tuple<bool, int, int>> fixed = {
        {false, 0, 10}, {true, 0, 0}, {true, 10, 0}, {true, 0, 10},
        {true, 2, 8}, {true, 0, 10}, {true, 10, 20}, {true, -10, 0},
        {false, -10, -9}, {false, 19, 20}, {false, -3, 4}, {true, -3, 4},
        {false, 0, 0}, {false, 10, 0}, {false, -60, 60}, {true, -20, -10},
        {true, 0, 10}, {true, 20, 30}, {false, -15, 25}, {false, -60, 60},
        {true, 0, 1}
    };
    for (auto [insert, l, r] : fixed) update(st, points, insert, l, r);
    mt19937 rng(141);
    for (int step = 0; step < 100000; ++step) {
        int l = int(rng() % 129) - 64, r = int(rng() % 129) - 64;
        if (l > r) swap(l, r);
        update(st, points, rng() % 2, l, r);
    }
    IntervalSet<long long, __int128_t> wide;
    wide.insert(LLONG_MIN, LLONG_MAX);
    __int128_t length = (__int128_t)LLONG_MAX - LLONG_MIN;
    assert(wide.total_length() == length);
    assert(wide.erase(-1, 1) == 2);
    assert(wide.total_length() == length - 2);
    auto it = wide.begin();
    static_assert(is_same_v<decltype(*it), const decltype(wide)::Interval&>);
    auto left = it++;
    assert(left->l == LLONG_MIN && left->r == -1);
    assert(it->l == 1 && it->r == LLONG_MAX);
    assert(prev(wide.end()) == it);
    auto first = wide.next_interval(LLONG_MIN);
    assert(first.l == LLONG_MIN && first.r == -1);
    auto gap = wide.next_interval(-1);
    assert(gap.l == 1 && gap.r == LLONG_MAX);
    auto boundary = wide.next_interval(1);
    assert(boundary.l == 1 && boundary.r == LLONG_MAX);
    auto end = wide.next_interval(LLONG_MAX);
    assert(end.l == -1 && end.r == -1);
    const auto* saved = &*left;
    int calls = 0;
    wide.insert(-1, 1, [&](auto a, auto b) {
        static_assert(is_same_v<decltype(a), long long>);
        assert(a == -1 && b == 1);
        ++calls;
    });
    assert(calls == 1 && &*wide.begin() == saved && saved->r == LLONG_MAX);
    assert(wide.total_length() == length);
}
