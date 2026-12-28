#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/segmenttree/persistent_segtree.cpp"

struct Monoid {
    using T = string;
    static inline int calls = 0;
    static T f(const T &a, const T &b) { ++calls; return a + b; }
    static T e() { return ""; }
};

template<class M, class F>
inline void check_search(const PersistentSegmentTree<M> &seg, int version,
                         const vector<typename M::T> &a, int end, F cond) {
    int left = end, right = end;
    auto acc = M::e();
    while(left && cond(M::f(a[left - 1], acc))) acc = M::f(a[--left], acc);
    acc = M::e();
    while(right < int(a.size()) && cond(M::f(acc, a[right]))) acc = M::f(acc, a[right++]);
    size_t nodes = seg.node.size(), values = seg.leaf.size();
    int versions = seg.versions();
    auto before = seg.query(version, 0, seg.n);
    assert(seg.search_left(version, end, cond) == left);
    assert(seg.search_right(version, end, cond) == right);
    if(version == seg.latest_version()) {
        assert(seg.search_left(end, cond) == left);
        assert(seg.search_right(end, cond) == right);
    }
    assert(seg.node.size() == nodes && seg.versions() == versions && seg.leaf.size() == values);
    assert(seg.query(version, 0, seg.n) == before);
}

inline void self_check() {
    PersistentSegmentTree<Monoid> large(1000000000);
    assert(large.node.size() == 1);
    int a = large.set(0, 0, "a");
    int b = large.add(a, 999999999, "z");
    int c = large.set(0, 500000000, "m");
    assert(large.query(0, 0, 1000000000) == "");
    assert(large.query(b, 0, 1000000000) == "az");
    assert(large.query(b, 1, 999999999) == "");
    assert(large.query(c, 0, 1000000000) == "m");
    assert(large.get(a, 999999999) == "" && large.get(b, 0) == "a");
    auto empty = [](const string &s) { return s.empty(); };
    for(int end : {0, 500000000, 1000000000}) {
        assert(large.search_right(0, end, empty) == 1000000000);
        assert(large.search_left(0, end, empty) == 0);
    }
    assert(large.search_right(b, 0, empty) == 0);
    assert(large.search_right(b, 1, empty) == 999999999);
    assert(large.search_left(b, 1000000000, empty) == 1000000000);
    assert(large.search_left(b, 999999999, empty) == 1);
    assert(large.search_right(c, 0, empty) == 500000000);
    assert(large.search_left(c, 1000000000, empty) == 500000001);
    assert(large.node.size() <= 94);

    mt19937 rng(166);
    for (int n = 0; n <= 35; ++n) for (bool from_array : {false, true}) {
        vector<string> initial(n);
        if (from_array) for (auto &s : initial) s = string(1, 'a' + rng() % 3);
        auto seg = from_array ? PersistentSegmentTree<Monoid>(initial) : PersistentSegmentTree<Monoid>(n);
        int groups = 1;
        while (groups * 4 <= n) groups *= 4;
        assert(seg.node.size() == 1 + (from_array ? (groups - 1) / 3U : 0U));
        assert(seg.leaf.size() == 4U + (from_array ? n : 0));
        vector<vector<string>> versions{initial};
        for(int end = 0; end <= n; ++end) check_search(seg, 0, initial, end, empty);
        for (int step = 0; step < 180; ++step) {
            int t = rng() % 2 ? seg.latest_version() : rng() % versions.size();
            int k = n ? rng() % n : 0;
            string s(1, 'a' + rng() % 3);
            auto next = versions[t];
            int at;
            if (step % 2) {
                at = t == seg.latest_version() ? seg.add(k, s) : seg.add(t, k, s);
                if (n) next[k] += s;
            } else {
                at = t == seg.latest_version() ? seg.set(k, s) : seg.set(t, k, s);
                if (n) next[k] = s;
            }
            assert(at == (int)versions.size());
            versions.push_back(next);
            assert(seg.versions() == (int)versions.size() && seg.latest_version() == at);
            size_t nodes = seg.node.size();
            for (int q = 0; q < 15; ++q) {
                int v = q == 0 ? t : q == 1 ? at : rng() % versions.size();
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                string expected;
                for (int i = l; i < r; ++i) expected += versions[v][i];
                assert(seg.query(v, l, r) == expected);
                if (v == at) assert(seg.query(l, r) == expected);
                if (n) {
                    Monoid::calls = 0;
                    assert(seg.get(v, k) == versions[v][k]);
                    assert(Monoid::calls == 0);
                }
                int limit = rng() % (2 * n + 1);
                auto cond = [&](const string &x) {
                    return int(x.size()) <= limit && x.find("ab") == string::npos;
                };
                check_search(seg, v, versions[v], q % 3 == 0 ? 0 : q % 3 == 1 ? n : l, cond);
            }
            if (n) {
                Monoid::calls = 0;
                assert(seg[k] == next[k]);
                assert(Monoid::calls == 0);
            }
            assert(seg.node.size() == nodes);
        }
    }
}

struct Sum {
    using T = long long;
    static T e() { return 0; }
    static T f(T a, T b) { return a + b; }
};

inline void sum_check() {
    for (int n : {1'500'000'000, INT_MAX}) {
        PersistentSegmentTree<Sum> seg(n);
        int last = n - 1;
        int first = seg.set(last, 7);
        auto saved = seg.root_cursor(first);
        assert(seg.node.size() <= 33);
        int second = seg.add(first, last - 1, 3);
        assert(seg.node.size() <= 65);
        int branch = seg.set(0, last, 11);
        int third = seg.add(second, 0, 1);
        int fourth = seg.add(third, last, 4);
        int middle = seg.set(fourth, n / 2, 6);
        auto at_most = [](long long x) { return x <= 6; };
        assert(seg.search_right(middle, 1, at_most) == last - 1);
        assert(seg.search_left(middle, last, at_most) == n / 2 + 1);
        assert(seg.get(middle, last) == 11 && seg.get(second, last) == 7);
        while (!saved.is_leaf()) {
            auto [l, r] = saved.range();
            auto children = seg.split(saved);
            assert(children.low.range() == make_pair(l, l + (r - l) / 2));
            assert(children.low.all_query() == 0 && children.high.all_query() == 7);
            saved = children.high;
        }
        assert(saved.index() == last);
        assert(seg.query(0, last - 1, n) == 0);
        assert(seg.get(first, last) == 7 && seg.get(first, last - 1) == 0);
        assert(seg.query(second, last - 1, n) == 10 && seg.query(second, 0, last) == 3);
        assert(seg.query(branch, last - 1, n) == 11 && seg.get(branch, last - 1) == 0);
    }
    mt19937 rng(206);
    for(int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 65}) {
        PersistentSegmentTree<Sum> seg(n);
        vector<vector<long long>> versions(1, vector<long long>(n));
        for(int step = 0; step < 200; ++step) {
            int t = rng() % versions.size(), k = n ? rng() % n : 0;
            auto a = versions[t];
            long long value = rng() % 20;
            if(n) a[k] = value;
            int id = seg.set(t, k, value);
            assert(id == int(versions.size()));
            versions.push_back(a);
            for(int q = 0; q < 10; ++q) {
                int v = q == 0 ? id : rng() % versions.size();
                long long limit = q == 0 ? 0 : q == 1 ? 20 * n : rng() % (20 * n + 1);
                auto cond = [&](long long x) { return x <= limit; };
                check_search(seg, v, versions[v], rng() % (n + 1), cond);
            }
        }
    }
}

struct Affine {
    struct T {
        unsigned a, b;
        bool operator==(const T& y) const { return a == y.a && b == y.b; }
    };
    static T e() { return {1, 0}; }
    static T f(T x, T y) { return {x.a * y.a, x.b * y.a + y.b}; }
};

inline void affine_check() {
    mt19937 rng(725);
    for (int n : {1, 2, 3, 8, 11, 32, 65, 129}) {
        vector<Affine::T> initial(n, Affine::e());
        PersistentSegmentTree<Affine> dense(initial), sparse(n);
        vector<vector<Affine::T>> versions{initial};
        for (int i = 0; i < 300; ++i) {
            int t = rng() % versions.size(), k = rng() % n;
            Affine::T x{unsigned(rng()), unsigned(rng())};
            auto next = versions[t];
            if (i % 2) {
                next[k] = Affine::f(next[k], x);
                dense.add(t, k, x);
                sparse.add(t, k, x);
            } else {
                next[k] = x;
                dense.set(t, k, x);
                sparse.set(t, k, x);
            }
            versions.push_back(next);
            assert(dense.get(k) == next[k] && sparse.get(k) == next[k]);
            for (int j = 0; j < 10; ++j) {
                int v = j == 0 ? i + 1 : rng() % versions.size();
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                auto expected = Affine::e();
                for (int h = l; h < r; ++h) expected = Affine::f(expected, versions[v][h]);
                assert(dense.query(v, l, r) == expected && sparse.query(v, l, r) == expected);
            }
        }
    }
}

inline void reserve_check() {
    PersistentSegmentTree<Sum> seg(vector<long long>{2, 3, 5}, 12);
    auto cur = seg.root_cursor();
    assert(seg.node.size() == 1 && seg.leaf.size() == 7 && seg.leaf.capacity() >= 16);
    int a = seg.set(0, 1, 8);
    int b = seg.add(0, 2, 4);
    seg.reserve(64);
    seg.reserve(1);
    assert(seg.leaf.capacity() >= 67 && seg.versions() == 3);
    assert(cur.all_query() == 10 && seg.split(cur).low.all_query() == 2);
    assert(seg.query(a, 0, 3) == 15 && seg.query(b, 0, 3) == 14);
    int c = seg.add(a, 0, 1);
    assert(seg.query(c, 0, 3) == 16 && seg.query(0, 0, 3) == 10);
    PersistentSegmentTree<Sum> unreserved(65536);
    for (int i = 0; i < 64; ++i) unreserved.add(i * 1023, i + 1);
    assert(unreserved.node.size() == 1 + 64 * 8);
    assert(unreserved.leaf.size() == 4 + 64);
    assert(unreserved.all_query() == 64 * 65 / 2);
    for (int n : {1, 2, 3, 4, 5, 16, 21, 31, 63, 64, 65, 256, 511, 1025}) {
        int h = 1;
        for (int i = n - 1; i; i >>= 1) ++h;
        int q = 2 * n + 1;
        size_t capacity = size_t(2 * n - 1) + size_t(q) * h;
        PersistentSegmentTree<Sum> tree(vector<long long>(n, 1), capacity);
        auto nodes = tree.node.data();
        auto cells = tree.leaf.data();
        for (int i = 0; i < q; ++i) tree.add(i % n, 1);
        assert(tree.node.data() == nodes && tree.leaf.data() == cells);
        assert(tree.all_query() == n + q && tree.all_query(0) == n);
        assert(tree.query(INT_MIN, INT_MAX) == n + q);
    }
}

inline void version_check() {
    using Tree = PersistentSegmentTree<Sum>;
    for (int n : {0, 1, 2, 3, 4, 5, 15, 16, 17}) {
        for (bool dense : {false, true}) {
            Tree seg = dense ? Tree(vector<long long>(n, 3)) : Tree(n);
            auto original = seg.root_cursor();
            int delta = n ? 1 : 0;
            long long initial = dense ? 3 * n : 0;
            for (int i = 1; i <= 100; ++i) {
                int k = n ? i % n : 0;
                int v = seg.add(i / 2, k, i);
                assert(v == i);
                if (i == 40) seg.reserve(4096);
                if (i == 80) seg.reserve(1);
                assert(seg.versions() == i + 1 && seg.latest_version() == i);
            }
            assert(original.all_query() == initial);
            for (int v = 0; v <= 100; ++v) {
                long long expected = initial;
                for (int i = v; i; i /= 2) expected += i * delta;
                assert(seg.all_query(v) == expected && seg.root_cursor(v).all_query() == expected);
                assert(seg.query(v, 0, n) == expected);
            }
            if (!n) assert(seg.node.size() == 1 && seg.leaf.size() == 4);
        }
    }
}

inline void cursor_check() {
    mt19937 rng(901);
    for (int n : {0, 1, 2, 3, 4, 5, 7, 9, 15, 16, 17, 34, 63, 64, 65, 251, 1025}) {
        vector<string> words(n);
        for (auto& w : words) w = char('a' + rng() % 26);
        PersistentSegmentTree<Monoid> tree(words);
        auto original = tree.root_cursor();
        auto saved = original;
        for (int i = 0; i < n; ++i) {
            tree.add(i, "x");
            if (!saved.is_leaf()) saved = tree.split(saved).high;
        }
        tree.reserve(10000);
        if (n) assert(saved.index() == n - 1 && saved.all_query() == words.back());
        auto visit = [&](auto&& self, auto cur, int t) -> void {
            auto [l, r] = cur.range();
            string expected;
            for (int i = l; i < r; ++i) expected += words[i] + (i < t ? "x" : "");
            assert(cur.all_query() == expected);
            if (r - l < 2) return;
            auto [low, high] = tree.split(cur);
            assert(low.range() == make_pair(l, l + (r - l) / 2));
            assert(high.range() == make_pair(l + (r - l) / 2, r));
            self(self, low, t);
            self(self, high, t);
        };
        visit(visit, original, 0);
        visit(visit, tree.root_cursor(n / 2), n / 2);
        visit(visit, tree.root_cursor(), n);
    }
}

struct Minimum {
    struct T {
        int value;
        explicit T(int value) : value(value) {}
    };
    static T f(const T& a, const T& b) { return T(min(a.value, b.value)); }
    static T e() { return T(INT_MAX); }
};

inline void non_default_check() {
    PersistentSegmentTree<Minimum> tree(67);
    int x = tree.add(3, Minimum::T(12));
    int y = tree.set(19, Minimum::T(1));
    for (int i = 0; i < 256; ++i) tree.set(0, i % 67, Minimum::T(i));
    assert(tree.query(0, 0, 67).value == INT_MAX);
    assert(tree.query(x, 0, 67).value == 12);
    assert(tree.query(y, 3, 19).value == 12);
    assert(tree.query(y, 4, 20).value == 1);
    auto cond = [](const Minimum::T& v) { return v.value >= 5; };
    assert(tree.search_right(y, 2, cond) == 19);
    assert(tree.search_left(y, 60, cond) == 20);
}

int main() {
    non_default_check();
    cursor_check();
    reserve_check();
    version_check();
    affine_check();
    self_check();
    sum_check();
}
