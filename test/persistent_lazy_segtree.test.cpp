#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/segmenttree/persistent_lazy_segtree.cpp"
#include "../datastructure/segmenttree/persistent_lazy_segtree.cpp"

struct AffineSum {
    static constexpr long long mod = 998244353;
    using T = array<long long, 2>;
    struct L { long long mul, add; };
    static T f(T a, T b) { return {(a[0] + b[0]) % mod, a[1] + b[1]}; }
    static T g(T value, L op) { return {(value[0] * op.mul + value[1] * op.add) % mod, value[1]}; }
    static L h(L a, L b) { return {a.mul * b.mul % mod, (a.add * b.mul + b.add) % mod}; }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
};

struct CharacterMap {
    using T = string;
    using L = array<int, 4>;
    static T f(const T &a, const T &b) { return a + b; }
    static T g(T value, const L &op) {
        for (char &c : value) c = 'a' + op[c - 'a'];
        return value;
    }
    static L h(L a, const L &b) {
        for (int &x : a) x = b[x];
        return a;
    }
    static T e() { return {}; }
    static L l() { return {0, 1, 2, 3}; }
};

template<class M, class Operation>
inline void exercise(vector<typename M::T> initial, Operation operation, mt19937 &rng) {
    using T = typename M::T;
    int n = initial.size(), height = 0;
    while ((1 << height) < n) ++height;
    PersistentLazySegmentTree<M> seg(initial);
    assert(seg.versions() == 1 && seg.latest_version() == 0);
    assert(seg.node.size() == (n ? 2 * (size_t)n - 1 : 0));
    auto allocated = [&] { return seg.node.size() + seg.pending.count; };
    vector<vector<T>> model{initial};
    auto check = [&](int t, int l, int r) {
        T expected = M::e();
        for (int i = l; i < r; ++i) expected = M::f(expected, model[t][i]);
        const auto &immutable = seg;
        size_t size = allocated(), capacity = seg.node.capacity();
        assert(immutable.query(t, l, r) == expected);
        if (l == 0 && r == n) assert(immutable.all_query(t) == expected);
        if (r - l == 1) assert(immutable.get(t, l) == expected);
        if (t == seg.latest_version()) {
            assert(immutable.query(l, r) == expected);
            if (l == 0 && r == n) assert(immutable.all_query() == expected);
            if (r - l == 1) assert(immutable.get(l) == expected);
        }
        assert(allocated() == size && seg.node.capacity() == capacity);
        assert(seg.versions() == (int)model.size());
    };
    auto update = [&](int t, int l, int r, const typename M::L &op) {
        auto values = model[t];
        for (int i = l; i < r; ++i) values[i] = M::g(values[i], op);
        size_t before = allocated();
        int id = t == seg.latest_version() ? seg.apply(l, r, op) : seg.apply(t, l, r, op);
        assert(id == (int)model.size());
        model.push_back(std::move(values));
        assert(allocated() - before <= (size_t)(4 * height + 1));
        if (l == r) assert(allocated() == before);
        return id;
    };
    auto copy = [&](int dst, int src, int l, int r) {
        auto values = model[dst];
        for (int i = l; i < r; ++i) values[i] = model[src][i];
        size_t before = allocated();
        int id = dst == seg.latest_version() ? seg.copy_range(src, l, r) : seg.copy_range(dst, src, l, r);
        assert(id == (int)model.size());
        model.push_back(std::move(values));
        assert(allocated() - before <= (size_t)(4 * height + 1));
        if (l == r || dst == src || (l == 0 && r == n)) assert(allocated() == before);
        return id;
    };
    int a = update(0, 0, n, operation()), b = update(a, 0, n, operation());
    int c = update(0, 0, n, operation());
    int d = copy(b, c, n / 3, n - n / 3);
    int e = copy(c, b, n / 4, n - n / 4);
    copy(d, e, 0, n);
    copy(b, b, 0, n);
    for (int step = 0; step < 300; ++step) {
        int t = rng() % model.size(), src = rng() % model.size();
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        if (step % 2) update(t, l, r, operation());
        else copy(t, src, l, r);
        assert(seg.latest_version() == (int)model.size() - 1);
        check(seg.latest_version(), 0, n);
        for (int i = 0; i < 8; ++i) {
            t = rng() % model.size();
            l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            check(t, l, r);
        }
    }
    for (int t = 0; t < (int)model.size(); ++t) {
        check(t, 0, n);
        for (int i = 0; i < n; ++i) check(t, i, i + 1);
    }
}

inline void shared_copy_check() {
    vector<AffineSum::T> values(17, {1, 1});
    PersistentLazySegmentTree<AffineSum> seg(values);
    int a = seg.apply(0, 0, 1, {2, 3});
    auto unchanged = [&](int dst, int src, int l, int r) {
        size_t before = seg.node.size();
        int version = seg.versions(), ops = seg.pending.count;
        int result = seg.copy_range(dst, src, l, r);
        assert(result == version && seg.pending.count == ops);
        assert(seg.versions() == version + 1);
        assert(seg.node.size() == before && seg.root[version] == seg.root[dst]);
    };
    unchanged(0, a, 1, 16);
    unchanged(a, 0, 1, 16);
    unchanged(a, 0, 5, 5);
    unchanged(a, a, 0, 17);
    int b = seg.apply(0, 0, 8, {3, 2});
    int c = seg.apply(b, 16, 17, {0, 10});
    unchanged(b, c, 2, 6);
    unchanged(c, b, 2, 6);
    size_t before = seg.node.size();
    int ops = seg.pending.count;
    int d = seg.apply(0, 0, 17, {2, 1});
    int e = seg.apply(0, 0, 17, {3, 2});
    assert(seg.node.size() == before && seg.pending.count == ops + 2);
    assert(seg.root[d] != seg.root[e]);
    int f = seg.copy_range(d, e, 3, 14);
    for (int k = 0; k < 17; ++k) {
        assert(seg.query(d, k, k + 1)[0] == 3);
        assert(seg.query(e, k, k + 1)[0] == 5);
        assert(seg.query(f, k, k + 1)[0] == (3 <= k && k < 14 ? 5 : 3));
    }
}

inline void full_range_check() {
    using M = AffineSum;
    vector<M::T> values(19, {1, 1}), expected{{1, 1}};
    PersistentLazySegmentTree<M> seg(values);
    for (int i = 1; i <= 5000; ++i) {
        M::L op{i % 7, i};
        seg.apply(0, 19, op);
        expected.push_back(M::g(expected.back(), op));
        assert(seg.get(i % 19) == expected.back());
    }
    assert(seg.node.size() == 37 && seg.pending.count == 5000);
    for (int t : {1, 2047, 2048, 2049, 4096, 5000}) {
        int u = seg.copy_range(5000, t, 3, 16);
        int v = seg.set(u, 4, {3, 1});
        int w = seg.apply(v, 2, 10, {5, 7});
        size_t before = seg.node.size();
        int ops = seg.pending.count;
        for (int k = 0; k < 19; ++k) {
            auto x = expected[3 <= k && k < 16 ? t : 5000];
            assert(seg.get(u, k) == x);
            if (k == 4) x = {3, 1};
            if (2 <= k && k < 10) x = M::g(x, {5, 7});
            assert(seg.get(w, k) == x && seg.get(t, k) == expected[t]);
            auto short_enough = [&](M::T sum) { return sum[1] <= k; };
            assert(seg.search_right(w, 0, short_enough) == k);
            assert(seg.search_left(w, 19, short_enough) == 19 - k);
        }
        assert(seg.pending.count == ops && seg.node.size() == before);
    }
}

struct AssignMax {
    using T = int;
    using L = int;
    static T e() { return 0; }
    static L l() { return -1; }
    static T f(T a, T b) { return max(a, b); }
    static T g(T a, L b) { return b == l() ? a : b; }
    static L h(L a, L b) { return b == l() ? a : b; }
};

inline void size_constructor_check() {
    PersistentLazySegmentTree<AssignMax> empty(0);
    int e = empty.apply(0, 0, 4);
    assert(empty.all_query(e) == 0 && empty.get(0) == 0);
    int n = INT_MAX;
    PersistentLazySegmentTree<AssignMax> seg(n);
    assert(seg.node.size() == 1);
    int a = seg.apply(0, n, 4);
    int b = seg.apply(0, n - 3, n, 9);
    int c = seg.copy_range(a, 0, n - 2);
    assert(seg.get(0, n - 1) == 0 && seg.all_query(a) == 4);
    assert(seg.get(b, n - 4) == 0 && seg.get(b, n - 1) == 9);
    assert(seg.get(n - 3) == 4 && seg.get(n - 2) == 9 && seg.all_query(c) == 9);
    auto at_most_four = [](int value) { return value <= 4; };
    assert(seg.search_right(0, at_most_four) == n - 2);
    assert(seg.search_left(n, at_most_four) == n);
    int d = seg.apply(a, 256, n - 257, 6);
    int u = seg.copy_range(d, b, n / 3, n - 2);
    assert(seg.search_right(d, 0, at_most_four) == 256);
    assert(seg.search_left(d, n, at_most_four) == n - 257);
    assert(seg.get(u, n / 3) == 0 && seg.get(u, n / 3 - 1) == 6);
    assert(seg.search_right(u, n / 3, at_most_four) == n - 3);
    assert(seg.get(u, n - 2) == 4 && seg.get(u, n - 1) == 4 && seg.all_query(u) == 9);
    assert(seg.get(d, n - 258) == 6 && seg.get(d, n - 257) == 4 && seg.all_query(0) == 0);
}

inline void reserve_check() {
    vector<AffineSum::T> values{{2, 1}, {3, 1}, {5, 1}};
    PersistentLazySegmentTree<AffineSum> seg(values, 12);
    assert(seg.node.size() == 5 && seg.node.capacity() >= 12);
    int a = seg.apply(0, 0, 3, {2, 1});
    seg.reserve(64);
    seg.reserve(1);
    assert(seg.node.capacity() >= 64 && seg.versions() == 2);
    int b = seg.copy_range(a, 0, 1, 3);
    int c = seg.apply(a, 1, 3, {3, 2});
    assert(seg.all_query(0)[0] == 10 && seg.all_query(a)[0] == 23);
    assert(seg.all_query(b)[0] == 13 && seg.all_query(c)[0] == 63);
}

inline void search_descent_check() {
    constexpr int n = 1024;
    PersistentLazySegmentTree<AffineSum> tree(vector<AffineSum::T>(n, {1, 1}));
    int t = tree.apply(0, n, {1, 2});
    int calls = 0;
    auto cond = [&](AffineSum::T v) {
        ++calls;
        return v[0] <= 3 * (n - 1);
    };
    [[maybe_unused]] int r = tree.search_right(t, 0, cond);
    assert(r == n - 1 && calls <= 11);
    calls = 0;
    [[maybe_unused]] int l = tree.search_left(t, n, cond);
    assert(l == 1 && calls <= 11);
    assert(tree.all_query(0)[0] == n);
}

inline void boundary_check() {
    using M = CharacterMap;
    mt19937 rng(781563);
    for (int n : {127, 128, 129, 255, 257, 4095, 4096, 4097, 65535, 65536, 65537}) {
        string init(n, 'a');
        for (char &c : init) c += rng() % 4;
        vector<string> v;
        for (char c : init) v.push_back(string(1, c));
        int height = 0;
        while ((1 << height) < n) ++height;
        PersistentLazySegmentTree<M> tr(v);
        vector<string> model{init};
        auto check = [&](int t, int a, int b) {
            auto sizes = [&]() { return make_tuple(tr.node.size(), tr.pending.count, tr.spans.count, tr.versions()); };
            auto before = sizes();
            const auto &view = tr;
            assert(view.all_query(t) == model[t]);
            assert(view.query(t, a, b) == model[t].substr(a, b - a));
            if (a < n) assert(view.get(t, a) == model[t].substr(a, 1));
            if (b > 0) assert(view.get(t, b - 1) == model[t].substr(b - 1, 1));
            auto prefix = [&](const string &x) {
                return (int)x.size() <= b - a && model[t].compare(a, x.size(), x) == 0;
            };
            auto suffix = [&](const string &x) {
                return (int)x.size() <= b - a && model[t].compare(b - x.size(), x.size(), x) == 0;
            };
            assert(view.search_right(t, a, prefix) == b);
            assert(view.search_left(t, b, suffix) == a);
            assert(sizes() == before);
        };
        int cut = n / 3;
        M::L flip = {2, 3, 0, 1};
        int t = tr.apply(0, 0, cut, flip);
        model.push_back(M::g(init.substr(0, cut), flip) + init.substr(cut));
        check(t, cut - 1, cut + 1);
        auto before = tr.node.size();
        int unchanged = tr.copy_range(t, 0, cut, n);
        assert(tr.root[unchanged] == tr.root[t] && tr.node.size() == before);
        model.push_back(model[t]);
        if (128 <= n && n <= 65536) assert(tr.node.size() == 2 * (size_t)n && tr.spans.count == 1);
        for (int i = 0; i < 100; ++i) {
            int dst = i % 4 == 0 ? t : rng() % model.size(), src = rng() % model.size();
            string next = model[dst];
            int l = i % 6 == 0 ? 0 : rng() % (n + 1), r = i % 7 == 0 ? n : rng() % (n + 1);
            if (l > r) swap(l, r);
            if (i % 5 == 0) {
                int k = i % 10 ? rng() % n : cut;
                next[k] = 'a' + rng() % 4;
                tr.set(dst, k, string(1, next[k]));
            } else if (i % 2 == 0) {
                next.replace(l, r - l, model[src], l, r - l);
                tr.copy_range(dst, src, l, r);
            } else {
                M::L op;
                for (int &x : op) x = rng() % 4;
                next.replace(l, r - l, M::g(next.substr(l, r - l), op));
                tr.apply(dst, l, r, op);
            }
            model.push_back(std::move(next));
            assert(tr.versions() == (int)model.size());
            assert(tr.node.size() <= 2 * (size_t)n - 1 + 2 * height * (model.size() - 1));
            check(tr.latest_version(), l, r);
            check(src, l / 2, n - (n - r) / 2);
            check(dst, l, l);
        }
        for (int i = 0; i < tr.versions(); ++i) check(i, cut - 1, cut + 2);
    }
}

inline void span_page_check() {
    int n = 257, q = 4600;
    PersistentLazySegmentTree<AffineSum> tr(vector<AffineSum::T>(n, {1, 1}));
    auto cut = [&](int v) { return 1 + (v * 131 % (n - 1)); };
    for (int v = 1; v <= q; ++v) tr.apply(0, 0, cut(v), {0, v});
    assert(tr.spans.count == q && tr.pending.count == 0);
    auto snapshot = tr;
    for (int v = q; v >= 1; --v) {
        int k = cut(v), sum = v * k + n - k;
        int t = tr.set(v, k - 1, {7, 1});
        assert(tr.all_query(t)[0] == sum - v + 7);
        assert(tr.get(t, k - 1)[0] == 7);
        assert(tr.get(v, k - 1)[0] == v && tr.get(v, k)[0] == 1);
        assert(tr.query(v, 0, n)[0] == sum);
        assert(snapshot.query(v, k - 1, k + 1)[0] == v + 1);
        assert(snapshot.all_query(v)[0] == sum);
    }
    assert(snapshot.spans.count == q && snapshot.pending.count == 0);
}

int main() {
    span_page_check();
    boundary_check();
    search_descent_check();
    reserve_check();
    size_constructor_check();
    shared_copy_check();
    full_range_check();
    for (unsigned seed : {39u, 2026u, 998244353u}) {
        mt19937 rng(seed);
        for (int trial = 0; trial < 40; ++trial) {
            int n = trial < 10 ? trial : rng() % 41;
            vector<AffineSum::T> numbers(n);
            vector<string> characters(n);
            for (int i = 0; i < n; ++i) {
                numbers[i] = {(long long)(rng() % AffineSum::mod), 1};
                characters[i] = string(1, 'a' + rng() % 4);
            }
            exercise<AffineSum>(numbers, [&] {
                return AffineSum::L{(long long)(rng() % 10), (long long)(rng() % 100)};
            }, rng);
            exercise<CharacterMap>(characters, [&] {
                CharacterMap::L op;
                for (int &x : op) x = rng() % 4;
                return op;
            }, rng);
        }
    }
}
