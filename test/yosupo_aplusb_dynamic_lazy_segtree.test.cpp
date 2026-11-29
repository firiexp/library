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
    seg.update(2, 7, {0, 3});
    seg.update(0, 9, {2, 1});
    seg.update(0, 9, {3, 2});
    assert(seg.query(0, 9) == "eecccccee");
    assert(seg.query(1, 8) == "eccccce");
    seg.update(1, 4, {0, 6});
    assert(seg.query(0, 9) == "egggcccee");
    assert(seg.query(3, 8) == "gccce");
}

void compare_dense() {
    mt19937 rng(559);
    for (int n = 0; n <= 40; ++n) {
        DynamicLazySegmentTree<LetterAffine> sparse(n);
        LazySegmentTree<LetterAffine> dense(vector<string>(n, "b"));
        for (int step = 0; step < 300; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (step % 5 == 0) l = 0, r = n;
            LetterAffine::L op{int(rng() % 7), int(rng() % 7)};
            sparse.update(l, r, op);
            dense.update(l, r, op);
            int a = rng() % (n + 1), b = rng() % (n + 1);
            if (a > b) swap(a, b);
            assert(sparse.query(a, b) == dense.query(a, b));
            assert(sparse.query(0, n) == dense.all_query());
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
        seg.update(l, r, x);
        assert(AddSum::initial_calls <= 4 * 60);
    };
    auto check = [&](long long l, long long r, long long sum) {
        AddSum::T expected{sum, r - l};
        assert(view.query(l, r) == expected);
    };
    check(123, n - 456, n - 579);
    update(0, n, 2);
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

int main() {
    check_affine_order();
    compare_dense();
    check_large_range();
}
