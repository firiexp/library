#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/interval/interval_map.cpp"
#include "../datastructure/interval/interval_map.cpp"

using Run = tuple<long long, long long, int>;

inline vector<Run> clipped_runs(const vector<int> &a, int l, int r) {
    vector<Run> result;
    for (int begin = l; begin < r;) {
        int end = begin + 1;
        while (end < r && a[end] == a[begin]) ++end;
        result.emplace_back(begin, end, a[begin]);
        begin = end;
    }
    return result;
}

inline void check_intervals(const IntervalMap<int> &intervals, const vector<int> &a, int l, int r) {
    if (l == 0 && r == (int)a.size()) {
        assert(!intervals.contains(-1) && !intervals.contains(r));
        assert(intervals.size() == (long long)clipped_runs(a, l, r).size());
        for (auto [begin, end, value] : clipped_runs(a, l, r)) {
            for (long long x : {begin, end - 1}) {
                assert(intervals.contains(x));
                auto seg = intervals.find_interval(x);
                assert(seg.l == begin && seg.r == end && seg.value == value);
            }
        }
    }
    vector<Run> actual;
    intervals.for_each_interval(l, r, [&](long long begin, long long end, auto &value) {
        static_assert(is_same_v<decltype(value), const int &>);
        actual.emplace_back(begin, end, value);
        assert(intervals.get(begin) == value && intervals.get(end - 1) == value);
    });
    assert(actual == clipped_runs(a, l, r));
}

inline void check(const vector<int> &initial, const vector<tuple<int, int, int>> &operations) {
    int n = initial.size();
    IntervalMap<int> intervals(initial), reference(n, 0);
    for (auto [l, r, value] : clipped_runs(initial, 0, n)) reference.assign(l, r, value);
    vector<int> a = initial;
    vector<long long> counts(5);
    for (int value : a) ++counts[value];
    long long pairs = 0;
    for (long long count : counts) pairs += count * (count - 1) / 2;
    check_intervals(intervals, a, 0, n);
    for (int i = 0; i < n; ++i) assert(intervals.get(i) == a[i]);
    auto change = [&](int color, long long delta) {
        pairs -= counts[color] * (counts[color] - 1) / 2;
        counts[color] += delta;
        pairs += counts[color] * (counts[color] - 1) / 2;
    };
    for (auto [l, r, color] : operations) {
        check_intervals(intervals, a, 0, n);
        check_intervals(intervals, a, l, r);
        check_intervals(intervals, a, l, l);
        check_intervals(intervals, a, r, r);
        vector<Run> removed;
        intervals.assign(l, r, color, [&](long long begin, long long end, const int &old) {
            assert(intervals.get(begin) == old && intervals.get(end - 1) == old);
            removed.emplace_back(begin, end, old);
            change(old, begin - end);
        });
        assert(removed == clipped_runs(a, l, r));
        vector<Run> reference_removed;
        reference.assign(l, r, color, [&](long long begin, long long end, const int &old) {
            reference_removed.emplace_back(begin, end, old);
        });
        assert(removed == reference_removed);
        change(color, r - l);
        fill(a.begin() + l, a.begin() + r, color);
        vector<long long> expected_counts(5);
        for (int i = 0; i < n; ++i) {
            assert(intervals.get(i) == a[i]);
            ++expected_counts[a[i]];
        }
        assert(counts == expected_counts);
        long long expected_pairs = 0;
        for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) expected_pairs += a[i] == a[j];
        assert(pairs == expected_pairs);
        check_intervals(intervals, a, 0, n);
        check_intervals(reference, a, 0, n);
        check_intervals(intervals, a, l, r);
    }
}

struct Value {
    const int value;
    explicit Value(int value) : value(value) {}
    Value(const Value &) = default;
    Value(Value &&) = delete;
    bool operator==(const Value &other) const { return value == other.value; }
};

inline void check_blocks() {
    IntervalMap uniform(129, 0);
    static_assert(is_same_v<decltype(uniform), IntervalMap<int>>);
    vector<int> a(129);
    for (int round = 0; round < 3; ++round) {
        for (int i = 128; i >= 0; --i) {
            uniform.assign(i, i + 1, i % 2);
            a[i] = i % 2;
        }
        check_intervals(uniform, a, 0, 129);
        IntervalMap copy(uniform);
        IntervalMap moved(std::move(copy));
        for (int i = 0; i < 64; ++i) {
            uniform.assign(i, 129 - i, i + 2, [&](long long l, long long r, const int &old) {
                assert(old == a[l] && old == a[r - 1]);
                assert(uniform.get(l) == old && uniform.get(r - 1) == old);
                uniform.for_each_interval(l, r, [&](long long, long long, const int &value) {
                    assert(&old == &value);
                });
            });
            fill(a.begin() + i, a.end() - i, i + 2);
            check_intervals(uniform, a, 0, 129);
        }
        assert(moved.size() == 129 && moved.get(1) == 1);
        uniform.assign(0, 129, 0);
        assert(uniform.size() == 1);
        fill(a.begin(), a.end(), 0);
    }
    IntervalMap<const int> fixed(3, 1);
    fixed.assign(1, 2, 2);
    assert(fixed.get(1) == 2);
    IntervalMap bits(vector<bool>{true, false, true});
    static_assert(is_same_v<decltype(bits), IntervalMap<bool>>);
    bits.assign(1, 2, true);
    assert(bits.size() == 1 && bits.get(1));
    IntervalMap real(5, 1.5);
    real.assign(1, 4, -0.5);
    assert(real.size() == 3 && real.find_interval(2).value == -0.5);
    IntervalMap generic(vector<Value>{Value(2), Value(1)});
    IntervalMap other(2, Value(1));
    static_assert(is_same_v<decltype(generic), IntervalMap<Value>>);
    static_assert(is_same_v<decltype(other), IntervalMap<Value>>);
    IntervalMap copied(generic);
    IntervalMap moved(std::move(copied));
    moved.assign(0, 1, other.get(0));
    assert(moved.size() == 1 && generic.size() == 2);
}

struct Color {
    int x;
    explicit Color(int x) : x(x) {}
    Color(const Color &) = default;
    Color &operator=(const Color &) = default;
    Color(Color &&) = delete;
    Color &operator=(Color &&) = delete;
    bool operator==(const Color &other) const { return x == other.x; }
};

inline void check_colors() {
    IntervalMap<Color> empty(vector<Color>{});
    assert(empty.size() == 0);
    vector<Color> a;
    for (int i = 0; i < 4097; ++i) a.emplace_back(i % 97);
    IntervalMap<Color> m(a), fill(int(a.size()), Color(0));
    for (int i = 0; i < int(a.size()); ++i) fill.assign(i, i + 1, a[i]);
    for (int i = 0; i < int(a.size()); ++i) {
        assert(m.get(i) == a[i] && fill.get(i) == a[i]);
    }
    for (auto *p : {&m, &fill}) {
        int expected = 1;
        p->assign(1, 4096, Color(0), [&](long long l, long long r, const Color &v) {
            assert(l == expected && r == l + 1 && v == a[l] && p->get(l) == v);
            ++expected;
        });
        assert(expected == 4096 && p->size() == 2);
        p->assign(4096, 4097, Color(0));
        assert(p->size() == 1 && p->find_interval(5).r == 4097);
        p->assign(120, 180, Color(1));
        assert(p->size() == 3 && p->get(152).x == 1);
    }
}

inline void check_pages() {
    for (int width : {16, 32, 48, 64, 96, 128, 256}) {
        vector<int> a(6 * width);
        for (int i = 0; i < int(a.size()); ++i) a[i] = i / 2;
        IntervalMap<int> m(a);
        m.assign(2 * width - 1, 4 * width, -1);
        fill(a.begin() + 2 * width - 1, a.begin() + 4 * width, -1);
        check_intervals(m, a, 0, int(a.size()));
    }

    constexpr int n = 32769;
    vector<int> a(n);
    for (int i = 0; i < n; ++i) a[i] = i / 2;
    IntervalMap<int> m(a), saved(0, 0);
    saved = m;
    auto initial = a;
    auto paint = [&](int l, int r, int c) {
        auto before = clipped_runs(a, l, r);
        auto count = m.size();
        int k = 0;
        m.assign(l, r, c, [&](long long x, long long y, const int &v) {
            assert(m.size() == count && k < int(before.size()));
            assert(before[k] == make_tuple(x, y, v));
            assert(m.get(x) == v && m.get(y - 1) == v);
            m.for_each_interval(x, y, [&](long long lo, long long hi, const int &u) {
                assert(lo == x && hi == y && &u == &v);
            });
            ++k;
        });
        assert(k == int(before.size()));
        fill(a.begin() + l, a.begin() + r, c);
        if (l != r) assert(m.get(l) == c && m.get(r - 1) == c);
    };
    mt19937 rng(48203);
    for (int i = 0; i < n; i += 2) paint(i, i + 1, -i - 1);
    check_intervals(m, a, 0, n);
    for (int i = 0; i < 24000; ++i) {
        int l = rng() % n, r = min(n, l + int(rng() % 19));
        paint(l, r, rng() % 5);
        if (!(i % 2048)) check_intervals(m, a, 0, n);
    }
    auto copy = m;
    auto snapshot = a;
    paint(1, n - 2, -1);
    paint(0, n, -1);
    check_intervals(m, a, 0, n);
    check_intervals(copy, snapshot, 0, n);
    check_intervals(saved, initial, 0, n);
    for (int i = n - 1; i >= 0; --i) paint(i, i + 1, i % 7);
    check_intervals(m, a, 0, n);
    for (int i = 0; i < n; ++i) paint(i, i + 1, 0);
    check_intervals(m, a, 0, n);
}

int main() {
    check_pages();
    check_colors();
    check_blocks();
    check({}, {{0, 0, 1}, {0, 0, 0}});
    check({0}, {{0, 1, 1}, {0, 1, 1}, {1, 1, 2}, {0, 1, 0}});
    check(vector<int>(10), {{2, 8, 1}, {4, 6, 2}, {4, 6, 1}, {2, 8, 0}, {0, 10, 0},
               {0, 3, 2}, {7, 10, 2}, {3, 7, 2}, {0, 10, 3}, {0, 0, 0}, {10, 10, 0}});
    check(vector<int>(100, 3), {{20, 80, 3}, {0, 20, 2}, {80, 100, 2}, {20, 80, 2}});
    check({0, 1, 2, 3, 4}, {{0, 5, 2}, {1, 4, 1}});
    vector<int> long_runs(1000, 1);
    fill(long_runs.begin() + 200, long_runs.begin() + 800, 2);
    check(long_runs, {{199, 801, 2}, {0, 1000, 1}});
    mt19937 rng(323);
    for (int trial = 0; trial < 200; ++trial) {
        int n = rng() % 50;
        vector<tuple<int, int, int>> operations;
        for (int i = 0; i < 200; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            operations.emplace_back(l, r, rng() % 5);
        }
        check(vector<int>(n), operations);
        vector<int> initial(n);
        for (int &value : initial) value = rng() % 5;
        check(initial, operations);
    }
    vector<Value> values{Value(1), Value(1), Value(2), Value(3), Value(3)};
    IntervalMap<Value> from_values(values);
    values.clear();
    vector<Run> generic_runs;
    from_values.assign(1, 4, Value(2), [&](long long l, long long r, const Value &value) {
        generic_runs.emplace_back(l, r, value.value);
    });
    assert((generic_runs == vector<Run>{{1, 2, 1}, {2, 3, 2}, {3, 4, 3}}));
    assert(from_values.get(0).value == 1 && from_values.get(4).value == 3);
    for (int i = 1; i < 4; ++i) assert(from_values.get(i).value == 2);
    IntervalMap<Value> empty_values(vector<Value>{});
    empty_values.assign(0, 0, Value(1));
    empty_values.for_each_interval(0, 0, [](long long, long long, const Value &) { assert(false); });
    IntervalMap<Value> generic(LLONG_MAX, Value(1));
    generic.assign(1, LLONG_MAX - 1, Value(2));
    auto run = generic.find_interval(LLONG_MAX - 1);
    static_assert(is_same_v<decltype(run.value), Value>);
    assert(run.l == LLONG_MAX - 1 && run.r == LLONG_MAX && run.value.value == 1);
    assert(generic.size() == 3 && !generic.contains(LLONG_MAX));
    vector<Run> large_runs;
    as_const(generic).for_each_interval(0, LLONG_MAX, [&](long long l, long long r, const Value &value) {
        large_runs.emplace_back(l, r, value.value);
    });
    assert((large_runs == vector<Run>{{0, 1, 1}, {1, LLONG_MAX - 1, 2}, {LLONG_MAX - 1, LLONG_MAX, 1}}));
    generic.assign(0, 1, generic.get(1));
    generic.assign(LLONG_MAX - 1, LLONG_MAX, Value(2));
    int calls = 0;
    generic.assign(0, LLONG_MAX, Value(3), [&](long long l, long long r, const Value &old) {
        assert(l == 0 && r == LLONG_MAX && old.value == 2);
        ++calls;
    });
    assert(calls == 1 && generic.get(0).value == 3 && generic.get(LLONG_MAX - 1).value == 3);

    int a = 1, b = 1, c = 2;
    IntervalMap<tuple<int &>> refs(vector<tuple<int &>>{tie(a), tie(a), tie(c), tie(a), tie(a)});
    refs.assign(1, 2, tie(b));
    assert(&get<0>(refs.get(1)) == &a);
    refs.assign(0, 1, tie(b));
    assert(&get<0>(refs.get(0)) == &b && &get<0>(refs.get(1)) == &b);
    refs.assign(0, 2, tie(c));
    assert(&get<0>(refs.get(0)) == &c && &get<0>(refs.get(3)) == &a);
    assert(a == 1 && b == 1 && c == 2);
    refs.assign(4, 5, tie(b), [&](long long l, long long r, const tuple<int &> &old) {
        assert(l == 4 && r == 5 && &get<0>(old) == &a);
        b = 3;
    });
    assert(&get<0>(refs.get(3)) == &a && &get<0>(refs.get(4)) == &b);
}
