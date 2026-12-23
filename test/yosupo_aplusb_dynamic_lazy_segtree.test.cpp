#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/segmenttree/dynamic_lazy_segtree.cpp"
#include "../datastructure/segmenttree/lazysegtree.cpp"

struct LetterAffine {
    using T = string;
    using L = array<int, 2>;
    static T initial(long long len) { return string(len, 'b'); }
    static T e() { return {}; }
    static L l() { return {1, 0}; }
    static T f(T a, T b) { return a + b; }
    static T g(T a, L op) {
        for (char &c : a) c = 'a' + ((c - 'a') * op[0] + op[1]) % 7;
        return a;
    }
    static L h(L a, L b) { return {a[0] * b[0] % 7, (a[1] * b[0] + b[1]) % 7}; }
};

void check_affine_order() {
    DynamicLazySegmentTree<LetterAffine> seg(9);
    seg.apply(2, 7, {0, 3});
    seg.apply(0, 9, {2, 1});
    seg.apply(0, 9, {3, 2});
    assert(seg.query(0, 9) == "eecccccee");
    assert(seg.query(1, 8) == "eccccce");
    seg.apply(1, 4, {0, 6});
    assert(seg.query(0, 9) == "egggcccee");
    assert(seg.query(3, 8) == "gccce");
}

void compare_dense() {
    mt19937 rng(559);
    for (int n = 0; n <= 40; ++n) {
        DynamicLazySegmentTree<LetterAffine> sparse(n);
        LazySegmentTree<LetterAffine> dense(vector<string>(n, "b"));
        string model(n, 'b');
        const auto &view = sparse;
        assert(view.size() == n && view.all_query() == model);
        if (n == 0) assert(view.get(0).empty());
        for (int step = 0; step < 300; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (step % 5 == 0) l = 0, r = n;
            LetterAffine::L op{int(rng() % 7), int(rng() % 7)};
            sparse.apply(l, r, op);
            dense.apply(l, r, op);
            for (int i = l; i < r; ++i) {
                model[i] = 'a' + ((model[i] - 'a') * op[0] + op[1]) % 7;
            }
            if (n && step % 4 == 2) {
                int k = rng() % n;
                string value(1, 'a' + rng() % 7);
                sparse.set(k, value);
                dense.set(k, value);
                model[k] = value[0];
            }
            int a = rng() % (n + 1), b = rng() % (n + 1);
            if (a > b) swap(a, b);
            assert(sparse.query(a, b) == dense.query(a, b));
            assert(view.all_query() == model && view.all_query() == dense.all_query());
            assert(view.query(a, b) == model.substr(a, b - a));
            if (a < n) assert(view.get(a) == model.substr(a, 1));
            int limit = rng() % (n + 1);
            auto cond = [&](const string &s) {
                return (int)s.size() <= limit && s.find("ab") == string::npos;
            };
            int left = b, right = a;
            while (left && cond(model.substr(left - 1, b - left + 1))) --left;
            while (right < n && cond(model.substr(a, right + 1 - a))) ++right;
            assert(view.search_left(b, cond) == left);
            assert(view.search_right(a, cond) == right);
        }
    }
}

struct AddSum {
    using T = array<long long, 2>;
    using L = long long;
    static inline int initial_calls = 0;
    static T initial(long long len) {
        ++initial_calls;
        return {len, len};
    }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L x) { return {a[0] + x * a[1], a[1]}; }
    static L h(L a, L b) { return a + b; }
};

void check_large_range() {
    constexpr long long n = 1'000'000'000'000'000'000LL;
    DynamicLazySegmentTree<AddSum> seg(n);
    const auto &view = seg;
    auto update = [&](long long l, long long r, long long x) {
        AddSum::initial_calls = 0;
        seg.apply(l, r, x);
        assert(AddSum::initial_calls <= 4);
    };
    auto check = [&](long long l, long long r, long long sum) {
        AddSum::T expected{sum, r - l};
        assert(view.query(l, r) == expected);
    };
    check(123, n - 456, n - 579);
    auto sum_at_most = [](long long limit) {
        return [limit](AddSum::T value) { return value[0] <= limit; };
    };
    assert(view.search_right(7, sum_at_most(n - 9)) == n - 2);
    assert(view.search_left(n - 3, sum_at_most(n - 8)) == 5);
    update(0, n, 2);
    assert(view.search_right(7, sum_at_most(19)) == 13);
    assert(view.search_left(n - 3, sum_at_most(20)) == n - 9);
    check(n / 2, n / 2 + 5, 15);
    update(n - 1, n, 4);
    update(0, 1, 1);
    update(n / 2 - 1, n / 2 + 2, 5);
    update(n, n, 8);
    check(0, 0, 0);
    check(n, n, 0);
    check(0, 2, 7);
    check(n - 2, n, 10);
    check(n / 2 - 2, n / 2 + 3, 30);
    check(0, n, 3 * n + 20);
}

struct Count {
    using T = array<long long, 2>;
    using L = int;
    static T initial(long long n) { return {0, n}; }
    static T e() { return {}; }
    static L l() { return 2; }
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L x) { return {(x & 1) * (a[1] - a[0]) + (x >> 1) * a[0], a[1]}; }
    static L h(L a, L b) { return (b >> (a & 1) & 1) | (b >> (a >> 1) & 1) << 1; }
};

void check_boundaries(long long n, long long offset) {
    DynamicLazySegmentTree<Count> tree(n);
    const auto &view = tree;
    mt19937 rng(9173);
    vector<int> values(128);
    for (int step = 0; step < 2000; ++step) {
        int l = rng() % 128, r = rng() % 128;
        if (l > r) swap(l, r);
        ++r;
        if (step % 3 == 0) {
            values[l] = rng() % 2;
            tree.set(offset + l, {values[l], 1});
        } else {
            int op = rng() % 4;
            tree.apply(offset + l, offset + r, op);
            for (int i = l; i < r; ++i) values[i] = op >> values[i] & 1;
        }
        int k = rng() % 129, limit = rng() % 60;
        auto cond = [&](Count::T v) { return v[0] <= limit; };
        int left = k, right = k, sum = 0;
        while (left && (sum += values[left - 1]) <= limit) --left;
        sum = 0;
        while (right < 128 && (sum += values[right]) <= limit) ++right;
        assert(view.search_right(offset + k, cond) == (right == 128 ? n : offset + right));
        assert(view.search_left(offset + k, cond) == (left ? offset + left : 0));
        assert(view.query(offset + l, offset + r)[0] == accumulate(values.begin() + l, values.begin() + r, 0));
        assert(view.all_query()[0] == accumulate(values.begin(), values.end(), 0));
    }
}

int main() {
    check_boundaries(128, 0);
    check_boundaries(LLONG_MAX, 0);
    check_boundaries(LLONG_MAX, (1LL << 62) - 63);
    check_boundaries(LLONG_MAX, LLONG_MAX - 128);
    check_affine_order();
    compare_dense();
    check_large_range();
}
