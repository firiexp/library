#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../datastructure/segmenttree/segtree.cpp"
#include "../datastructure/segmenttree/lazysegtree.cpp"
#include "../datastructure/segmenttree/dualsegtree.cpp"

struct Sum {
    using T = long long;
    static T e() { return 0; }
    static T f(T a, T b) { return a + b; }
};

struct SumAffine {
    using T = pair<long long, int>;
    using L = pair<long long, long long>;
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
    static T f(T a, T b) { return {a.first + b.first, a.second + b.second}; }
    static T g(T a, L b) { return {a.first * b.first + a.second * b.second, a.second}; }
    static L h(L a, L b) { return {a.first * b.first, a.second * b.first + b.second}; }
};

struct Affine {
    using T = SumAffine::L;
    static T e() { return SumAffine::l(); }
    static T f(T a, T b) { return SumAffine::h(a, b); }
};

struct Concat {
    using T = string;
    static T e() { return ""; }
    static T f(const T &a, const T &b) { return a + b; }
};

struct ConcatMap : Concat {
    using L = array<int, 3>;
    static L l() { return {0, 1, 2}; }
    static T g(T a, L b) {
        for(char &c : a) c = 'a' + b[c - 'a'];
        return a;
    }
    static L h(L a, L b) { return {b[a[0]], b[a[1]], b[a[2]]}; }
};

struct CharacterMap {
    using T = ConcatMap::L;
    static T e() { return ConcatMap::l(); }
    static T f(T a, T b) { return ConcatMap::h(a, b); }
};

struct CountedConcatMap : ConcatMap {
    static inline int products = 0;
    static T f(const T &a, const T &b) {
        ++products;
        return a + b;
    }
};

void minimal_check() {
    SegmentTree<Sum> plain(1);
    plain.set(0, 1);
    plain.build();
    assert(plain.search_left(1, [](auto x) { return x < 1; }) == 1);

    LazySegmentTree<SumAffine> lazy(1);
    lazy.set(0, {0, 1});
    lazy.build();
    lazy.update(0, 1, {1, 5});
    assert(lazy.search_right(0, [](auto x) { return x.first < 1; }) == 0);
    lazy.update(0, SumAffine::T{2, 1});
    assert(lazy.query(0, 1).first == 2);
    lazy.update(1, 1, {1, 5});
    assert(lazy.query(0, 1).first == 2);

    DualSegmentTree<Sum> dual(2);
    dual.update(0, 1, 7);
    dual.update(2, 2, 5);
    assert(dual[0] == 7 && dual[1] == 0);
}

void access_check() {
    const vector<string> values{"a", "b", "c", "a"};
    const SegmentTree<CountedConcatMap> plain(values);
    LazySegmentTree<CountedConcatMap> lazy(values);
    lazy.update(1, 2, {2, 2, 2});
    lazy.update(0, 4, {1, 2, 0});
    CountedConcatMap::products = 0;
    assert(plain.all_query() == "abca");
    assert(as_const(lazy).all_query() == "baab");
    assert(lazy.get(1) == "a");
    assert(lazy[3] == "b");
    assert(CountedConcatMap::products == 0);
}

void exhaustive_search_check() {
    // Includes singleton and power-of-two right boundaries.
    for (int n = 0, count = 1; n <= 7; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            vector<int> a(n);
            SegmentTree<Sum> seg(n);
            int digits = mask;
            for (int i = 0; i < n; ++i, digits /= 3) seg.set(i, a[i] = digits % 3);
            seg.build();
            for (int end = 0; end <= n; ++end) {
                for (int limit = 0; limit <= 2 * n + 1; ++limit) {
                    auto cond = [&](auto x) { return x <= limit; };
                    int left = end, right = end, sum = 0;
                    while (left > 0 && sum + a[left - 1] <= limit) sum += a[--left];
                    sum = 0;
                    while (right < n && sum + a[right] <= limit) sum += a[right++];
                    assert(seg.search_left(end, cond) == left);
                    assert(seg.search_right(end, cond) == right);
                }
            }
        }
    }
}

void mixed_update_check() {
    mt19937 rng(20261003);
    for (int n = 0; n <= 65; ++n) {
        LazySegmentTree<SumAffine> lazy(n);
        DualSegmentTree<Affine> dual(n);
        SegmentTree<Sum> plain(n);
        vector<long long> a(n), b(n);
        for (int i = 0; i < n; ++i) lazy.set(i, {0, 1});
        lazy.build();
        plain.build();
        for (int step = 0; step < 500; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            // Assignment and addition are noncommutative affine actions.
            Affine::T op = {rng() % 2, rng() % 8};
            lazy.update(l, r, op);
            dual.update(l, r, op);
            for (int i = l; i < r; ++i) {
                a[i] = a[i] * op.first + op.second;
                b[i] = b[i] * op.first + op.second;
                plain.update(i, a[i]);
            }
            if (n && step % 3 == 0) {
                int i = rng() % n;
                a[i] = rng() % 20;
                lazy.update(i, SumAffine::T{a[i], 1});
                plain.update(i, a[i]);
            }
            for (int end : {0, n / 2, n}) {
                lazy.update(end, end, {0, 99});
                dual.update(end, end, {0, 99});
                assert(lazy.query(end, end) == SumAffine::e());
            }
            long long limit = rng() % 100;
            int end = rng() % (n + 1), left = end, right = end;
            long long sum = 0;
            while (left > 0 && sum + a[left - 1] <= limit) sum += a[--left];
            sum = 0;
            while (right < n && sum + a[right] <= limit) sum += a[right++];
            auto cond = [&](auto x) { return x.first <= limit; };
            assert(lazy.search_left(end, cond) == left);
            assert(lazy.search_right(end, cond) == right);
            assert(plain.search_left(end, [&](auto x) { return x <= limit; }) == left);
            assert(plain.search_right(end, [&](auto x) { return x <= limit; }) == right);
            assert(lazy.query(l, r).first == accumulate(a.begin() + l, a.begin() + r, 0LL));
            assert(plain.query(l, r) == lazy.query(l, r).first);
            for (int i = 0; i < n; ++i) {
                assert(lazy.query(i, i + 1).first == a[i]);
                assert(dual[i].second == b[i]); // Apply the composed action to zero.
            }
        }
    }
}

void noncommutative_search_check() {
    mt19937 rng(67);
    for (int n = 0; n <= 32; ++n) {
        vector<string> values(n);
        string s(n, 'a');
        for (int i = 0; i < n; ++i) {
            s[i] = 'a' + rng() % 3;
            values[i] = s[i];
        }
        SegmentTree<Concat> seg(values);
        const auto &view = seg;
        assert(view.all_query() == s);
        for (int step = 0; step < 100; ++step) {
            if (n) {
                int i = rng() % n;
                seg.update(i, string(1, s[i] = 'a' + rng() % 3));
            }
            assert(view.all_query() == s);
            int limit = rng() % (n + 1);
            auto cond = [&](const string &x) {
                return int(x.size()) <= limit && x.find("ab") == string::npos;
            };
            for (int end = 0; end <= n; ++end) {
                int left = end, right = end;
                while (left > 0 && cond(s.substr(left - 1, end - left + 1))) --left;
                while (right < n && cond(s.substr(end, right - end + 1))) ++right;
                assert(view.search_left(end, cond) == left);
                assert(view.search_right(end, cond) == right);
                assert(view.query(left, right) == s.substr(left, right - left));
            }
        }
    }
}

void deferred_action_check() {
    mt19937 rng(197);
    for(int n = 0; n <= 65; ++n) {
        DualSegmentTree<CharacterMap> dual(n);
        string initial(n, 'a');
        vector<string> values(n);
        for(int i = 0; i < n; ++i) {
            initial[i] += rng() % 3;
            values[i] = initial[i];
        }
        LazySegmentTree<ConcatMap> lazy(values);
        assert(lazy.all_query() == initial);
        string a = initial, b = initial;
        for(int step = 0; step < 240; ++step) {
            int l = 0, r = n;
            if(step % 4 == 1) {
                int len = 1 << (rng() % 7);
                l = (rng() % (n / len + 1)) * len;
                r = min(n, l + len);
            } else if(step % 4 == 2) {
                l = rng() % (n + 1); r = rng() % (n + 1);
                if(l > r) swap(l, r);
            } else if(step % 4 == 3) {
                l = rng() % (n + 1); r = min(n, l + 1);
            }
            CharacterMap::T op;
            for(auto &x : op) x = rng() % 3;
            lazy.update(l, r, op);
            dual.update(l, r, op);
            for(int i = l; i < r; ++i) {
                a[i] = 'a' + op[a[i] - 'a'];
                b[i] = 'a' + op[b[i] - 'a'];
            }
            if(n && step % 9 == 0) {
                int k = rng() % n;
                a[k] = 'a' + rng() % 3;
                lazy.update(k, a.substr(k, 1));
            }
            assert(lazy.all_query() == a);
            if(step % 8 != 0) continue;
            assert(lazy.query(0, n) == a);
            assert(lazy.query(l, r) == a.substr(l, r - l));
            int limit = rng() % (n + 1);
            auto cond = [&](const string &s) {
                return int(s.size()) <= limit && s.find("ab") == string::npos;
            };
            for(int end : {0, int(rng() % (n + 1)), n}) {
                int left = end, right = end;
                while(left && cond(a.substr(left - 1, end - left + 1))) --left;
                while(right < n && cond(a.substr(end, right - end + 1))) ++right;
                assert(lazy.search_left(end, cond) == left);
                assert(lazy.search_right(end, cond) == right);
            }
            if(n) {
                int k = rng() % n;
                assert(lazy.get(k) == a.substr(k, 1));
                assert('a' + dual[k][initial[k] - 'a'] == b[k]);
            }
        }
        for(int k = 0; k < n; ++k) {
            assert(lazy[k] == a.substr(k, 1));
            assert(lazy.query(k, k + 1) == a.substr(k, 1));
            assert('a' + dual[k][initial[k] - 'a'] == b[k]);
        }
    }
}

template<template<class> class Tree>
void search_product_check() {
    for(int n = 0; n <= 33; ++n) {
        Tree<CountedConcatMap> seg(n);
        for(int i = 0; i < n; ++i) seg.set(i, "a");
        seg.build();
        for(int end = 0; end <= n; ++end) for(int limit : {0, 1, n / 2, n}) {
            int predicates = 0;
            auto cond = [&](const string &s) {
                ++predicates;
                return int(s.size()) <= limit;
            };
            CountedConcatMap::products = 0;
            assert(seg.search_right(end, cond) == min(n, end + limit));
            assert(CountedConcatMap::products == predicates);
            predicates = CountedConcatMap::products = 0;
            assert(seg.search_left(end, cond) == max(0, end - limit));
            assert(CountedConcatMap::products == predicates);
        }
    }
}

int main() {
    minimal_check();
    access_check();
    exhaustive_search_check();
    mixed_update_check();
    noncommutative_search_check();
    deferred_action_check();
    search_product_check<SegmentTree>();
    search_product_check<LazySegmentTree>();
}
