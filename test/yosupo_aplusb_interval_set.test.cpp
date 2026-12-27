#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/interval/interval_set.cpp"

inline void check(const IntervalSet<int>& st, const set<int>& points) {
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

inline void update(IntervalSet<int>& st, set<int>& points, bool insert, int l, int r) {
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

template<class T>
inline void extremes() {
    if constexpr (numeric_limits<T>::is_bounded) {
        using U = make_unsigned_t<T>;
        T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
        IntervalSet<T, U> st;
        st.insert(lo, hi);
        assert(st.total_length() == numeric_limits<U>::max());
        assert(st.mex(lo) == hi && st.find_interval(lo).r == hi);
        auto missing = st.next_interval(hi);
        assert(missing.l == T(-1) && missing.r == T(-1));
        auto removed = st.erase(T(1), T(2));
        assert(removed == 1 && st.size() == 2 && st.mex(T(1)) == T(1));
        assert(st.covered_length(lo, hi) == numeric_limits<U>::max() - 1);
        st.insert(T(1), T(2));
        removed = st.erase(lo, hi);
        assert(removed == numeric_limits<U>::max() && st.empty());
    }
}

struct Coordinate {
    int x;
    explicit Coordinate(int x) : x(x) {}
    bool operator<(const Coordinate &other) const { return x < other.x; }
};

struct Length {
    int x;
    Length(int x) : x(x) {}
    explicit Length(Coordinate c) : x(c.x) {}
    Length operator-(Length b) const { return x - b.x; }
    void operator+=(Length b) { x += b.x; }
    void operator-=(Length b) { x -= b.x; }
};

inline void check_blocks() {
    IntervalSet<Coordinate, Length> custom;
    for (int i = 400; i >= 0; --i) custom.insert(Coordinate(2 * i), Coordinate(2 * i + 1));
    assert(custom.covered_length(Coordinate(0), Coordinate(801)).x == 401);
    custom.insert(Coordinate(1), Coordinate(800));
    auto len = custom.erase(Coordinate(2), Coordinate(800));
    assert(len.x == 798 && custom.total_length().x == 3);
    assert(custom.prev_interval(Coordinate(-1)).l.x == -1);

    constexpr int n = 4096;
    IntervalSet<int> st;
    vector<int> a(n);
    mt19937 rng(131);
    for (int i = 0; i < n; i += 2) {
        st.insert(i, i + 1);
        a[i] = 1;
    }
    auto copy = st;
    for (int step = 0; step < 30000; ++step) {
        int l = rng() % n, r = min(n, l + int(rng() % 6) + 1);
        if (step % 1500 == 0) r = min(n, l + 512);
        int covered = accumulate(a.begin() + l, a.begin() + r, 0);
        assert(st.covered_length(l, r) == covered);
        int value = rng() % 2;
        if (value) st.insert(l, r);
        else {
            auto removed = st.erase(l, r);
            assert(removed == covered);
        }
        fill(a.begin() + l, a.begin() + r, value);
        int x = rng() % n, p = x, q = x;
        while (p >= 0 && !a[p]) --p;
        while (q < n && !a[q]) ++q;
        auto before = st.prev_interval(x), after = st.next_interval(x);
        assert((p < 0 ? before.l == -1 : min(before.r - 1, x) == p));
        assert((q == n ? after.l == -1 : max(after.l, x) == q));
        if (step % 127) continue;
        auto list = st.intervals();
        auto it = st.end();
        assert(st.size() == int(list.size()));
        for (int i = st.size() - 1; i >= 0; --i) {
            --it;
            assert(it->l == list[i].l && it->r == list[i].r);
            if (i) assert(list[i - 1].r < it->l);
        }
        assert(it == st.begin());
        assert(st.total_length() == accumulate(a.begin(), a.end(), 0));
        for (int i = 0; i < n; ++i) assert(st.contains(i) == bool(a[i]));
    }
    assert(copy.size() == n / 2);
    int calls = 0;
    copy.insert(0, n, [&](int l, int r) {
        assert(l == 2 * calls + 1 && r == l + 1 && copy.size() == n / 2);
        ++calls;
    });
    assert(calls == n / 2 && copy.total_length() == n);
    copy.clear();
    assert(copy.empty() && copy.begin() == copy.end() && copy.total_length() == 0);
}

inline void check_rebuild() {
    constexpr int n = 1 << 16;
    mt19937 rng(20261227);
    IntervalSet<int> st;
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    shuffle(order.begin(), order.end(), rng);
    for (int i : order) st.insert(3 * i, 3 * i + 1);
    auto original = st;
    for (int round = 0; round < 3; ++round) {
        for (int i : order) {
            if (i % 32 == round) continue;
            auto removed = st.erase(3 * i, 3 * i + 1);
            assert(removed == 1);
        }
        assert(st.size() == n / 32 && st.total_length() == n / 32);
        int next = round;
        for (auto [l, r] : st) {
            assert(l == 3 * next && r == l + 1);
            next += 32;
        }
        assert(next == n + round);
        shuffle(order.begin(), order.end(), rng);
        for (int i : order) {
            auto seg = st.insert(3 * i, 3 * i + 1);
            assert(seg.l == 3 * i && seg.r == seg.l + 1);
        }
        auto it = st.end();
        for (int i = n - 1; i >= 0; --i) {
            --it;
            assert(it->l == 3 * i && it->r == 3 * i + 1);
            assert(st.prev_interval(3 * i + 1).l == 3 * i);
            assert(st.next_interval(3 * i + 1).l == (i == n - 1 ? -1 : 3 * i + 3));
        }
        assert(it == st.begin());
    }
    int calls = 0;
    st.insert(-1, 3 * n, [&](int l, int r) {
        assert(l == 3 * calls - (calls ? 2 : 1) && r == 3 * calls);
        assert(st.size() == n);
        ++calls;
    });
    assert(calls == n + 1 && st.size() == 1 && st.total_length() == 3 * n + 1);
    auto length = original.erase(0, 3 * n);
    assert(length == n && original.empty());
    original.insert(0, 1);
    assert(original.size() == 1 && original.contains(0));
    auto moved = std::move(original);
    assert(original.empty() && original.begin() == original.end());
    original = std::move(moved);
    assert(moved.empty() && original.size() == 1 && original.contains(0));
}

template<class T>
inline void check_front() {
    constexpr int n = 8192;
    IntervalSet<T> st;
    for (int i = n; i > 0; --i) {
        st.insert(4 * i, 4 * i + 1);
        assert(st.prev_interval(4 * i - 1).l == -1);
        assert(st.prev_interval(4 * i).l == 4 * i);
    }
    for (int i = 1; i <= n; ++i) {
        T x = 4 * i;
        st.insert(x - 2, x);
        assert(st.prev_interval(x - 1).l == x - 2);
        auto a = st.erase(x - 2, x - 1);
        assert(a == 1 && st.next_interval(x - 2).l == x - 1);
        auto b = st.erase(x - 1, x + 1);
        assert(b == 2 && st.prev_interval(x + 1).l == -1);
        assert(st.size() == n - i);
    }
    assert(st.empty() && st.total_length() == 0);
}

int main() {
    check_front<int>();
    check_front<long long>();
    extremes<signed char>();
    extremes<unsigned char>();
    extremes<short>();
    extremes<unsigned short>();
    extremes<int>();
    extremes<unsigned>();
    extremes<long long>();
    extremes<uint64_t>();
    IntervalSet<uint64_t> crossover;
    uint64_t mid = uint64_t(1) << 63;
    crossover.insert(mid - 10, mid + 10);
    assert(crossover.total_length() == 20);
#if defined(__SIZEOF_INT128__)
    for (__int128_t a : {__int128_t(LLONG_MAX), __int128_t(LLONG_MIN) - 1, (__int128_t(1) << 100) + LLONG_MAX}) {
        IntervalSet<__int128_t> narrow;
        narrow.insert(a, a + 1);
        assert(narrow.total_length() == 1);
        narrow.insert(a - 3, a + 4);
        assert(narrow.covered_length(a - 2, a + 2) == 4);
        [[maybe_unused]] auto erased = narrow.erase(a, a + 1);
        assert(erased == 1 && narrow.total_length() == 6);
    }
    IntervalSet<__uint128_t, __int128_t> large;
    __uint128_t center = __uint128_t(1) << 127;
    large.insert(center - 1, center + 1);
    assert(large.total_length() == 2);
    IntervalSet<__int128_t, __uint128_t> full;
    full.insert(numeric_limits<__int128_t>::min(), numeric_limits<__int128_t>::max());
    assert(full.total_length() == ~__uint128_t(0));
#endif
    check_blocks();
    check_rebuild();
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
#if defined(__SIZEOF_INT128__)
    using Wide = __int128_t;
#else
    using Wide = uint64_t;
#endif
    IntervalSet<long long, Wide> wide;
    wide.insert(LLONG_MIN, LLONG_MAX);
    Wide length = numeric_limits<uint64_t>::max();
    assert(wide.total_length() == length);
    auto removed = wide.erase(-1, 1);
    assert(removed == 2);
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
