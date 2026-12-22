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
    plain.set_raw(0, 1);
    plain.build();
    assert(plain.search_left(1, [](auto x) { return x < 1; }) == 1);

    LazySegmentTree<SumAffine> lazy(1);
    lazy.set_raw(0, {0, 1});
    lazy.build();
    lazy.apply(0, 1, {1, 5});
    assert(lazy.search_right(0, [](auto x) { return x.first < 1; }) == 0);
    lazy.set(0, SumAffine::T{2, 1});
    assert(lazy.query(0, 1).first == 2);
    lazy.apply(1, 1, {1, 5});
    assert(lazy.query(0, 1).first == 2);

    DualSegmentTree<Sum> dual(2);
    dual.apply(0, 1, 7);
    dual.apply(2, 2, 5);
    assert(dual[0] == 7 && dual[1] == 0);
}

void access_check() {
    const vector<string> values{"a", "b", "c", "a"};
    const SegmentTree<CountedConcatMap> plain(values);
    LazySegmentTree<CountedConcatMap> lazy(values);
    lazy.apply(1, 2, {2, 2, 2});
    lazy.apply(0, 4, {1, 2, 0});
    CountedConcatMap::products = 0;
    assert(plain.all_query() == "abca");
    assert(as_const(lazy).all_query() == "baab");
    assert(lazy.get(1) == "a");
    assert(lazy[3] == "b");
    assert(CountedConcatMap::products == 0);
    assert(plain.query(0, 4) == "abca" && lazy.query(0, 4) == "baab");
    assert(CountedConcatMap::products == 0);
}

void point_action_check() {
    for (int h = 0; h <= 10; ++h) {
        int n = 1 << h;
        LazySegmentTree<CountedConcatMap> lazy(vector<string>(n, "a"));
        string expected(n, 'a');
        for (int k : {0, n / 2, n - 1}) {
            CountedConcatMap::products = 0;
            lazy.apply(0, n, {1, 2, 0});
            for (char &c : expected) c = c == 'c' ? 'a' : c + 1;
            assert(CountedConcatMap::products == 0);
            lazy.apply(k, k + 1, {2, 2, 2});
            expected[k] = 'c';
            assert(CountedConcatMap::products == h && lazy.all_query() == expected);
            for (int i = 0; i < n; ++i) assert(lazy.query(i, i + 1) == expected.substr(i, 1));
            assert(CountedConcatMap::products == h);
        }
    }
}

void exhaustive_search_check() {
    for (int n = 0, count = 1; n <= 7; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            vector<int> a(n);
            SegmentTree<Sum> seg(n);
            int digits = mask;
            for (int i = 0; i < n; ++i, digits /= 3) seg.set_raw(i, a[i] = digits % 3);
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
        for (int i = 0; i < n; ++i) lazy.set_raw(i, {0, 1});
        lazy.build();
        plain.build();
        for (int step = 0; step < 500; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            // Assignment and addition are noncommutative affine actions.
            Affine::T op = {rng() % 2, rng() % 8};
            lazy.apply(l, r, op);
            dual.apply(l, r, op);
            for (int i = l; i < r; ++i) {
                a[i] = a[i] * op.first + op.second;
                b[i] = b[i] * op.first + op.second;
                plain.set(i, a[i]);
            }
            if (n && step % 3 == 0) {
                int i = rng() % n;
                a[i] = rng() % 20;
                lazy.set(i, SumAffine::T{a[i], 1});
                plain.set(i, a[i]);
            }
            for (int end : {0, n / 2, n}) {
                lazy.apply(end, end, {0, 99});
                dual.apply(end, end, {0, 99});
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
                seg.set(i, string(1, s[i] = 'a' + rng() % 3));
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
            lazy.apply(l, r, op);
            dual.apply(l, r, op);
            for(int i = l; i < r; ++i) {
                a[i] = 'a' + op[a[i] - 'a'];
                b[i] = 'a' + op[b[i] - 'a'];
            }
            if(n && step % 9 == 0) {
                int k = rng() % n;
                a[k] = 'a' + rng() % 3;
                lazy.set(k, a.substr(k, 1));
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
        for(int i = 0; i < n; ++i) seg.set_raw(i, "a");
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

struct WordXor {
    struct T {
        uint64_t value;
        bool odd;
        T(uint64_t value, bool odd) : value(value), odd(odd) {}
    };
    struct L {
        uint64_t value;
        explicit L(uint64_t value) : value(value) {}
        bool operator==(const L &other) const { return value == other.value; }
    };
    static T e() { return {0, false}; }
    static L l() { return L(0); }
    static T f(const T &a, const T &b) { return {a.value ^ b.value, a.odd != b.odd}; }
    static T g(const T &a, const L &b) { return {a.value ^ (a.odd ? b.value : 0), a.odd}; }
    static L h(const L &a, const L &b) { return L(a.value ^ b.value); }
};

struct Masks {
    using T = WordXor::L;
    static T e() { return WordXor::l(); }
    static T f(const T &a, const T &b) { return WordXor::h(a, b); }
};

void range_check() {
    for (int h = 0; h <= numeric_limits<int>::digits - 2; ++h) {
        unsigned sz = 1u << h;
        assert(unsigned(segment_tree_detail::capacity(sz)) == sz);
        for (unsigned a : {0u, 1u, sz / 3, sz / 2, sz - 1}) {
            for (unsigned b : {a + 1, sz / 2, sz / 2 + 1, sz - 1, sz}) {
                if (a >= b || b > sz) continue;
                segment_tree_detail::Range range(sz + a, sz + b);
                vector<pair<unsigned, unsigned>> cover;
                int level = 0, top = 0;
                range.visit(level, [&](unsigned k) {
                    unsigned width = 1;
                    int depth = 0;
                    while (k < sz) k *= 2, width *= 2, ++depth;
                    top = max(top, depth);
                    cover.emplace_back(k - sz, k - sz + width);
                });
                sort(cover.begin(), cover.end());
                unsigned end = a;
                for (auto [l, r] : cover) {
                    assert(l == end);
                    end = r;
                }
                assert(end == b && level == top);
            }
        }
    }
}

void xor_check() {
    using T = WordXor::T;
    using L = WordXor::L;
    const uint64_t masks[] = {0, uint64_t(LLONG_MIN), uint64_t(LLONG_MAX), UINT64_MAX};
    for (int n : {0, 1, 2, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        vector<T> a(n, T(UINT64_MAX, true));
        SegmentTree<WordXor> tree(a);
        LazySegmentTree<WordXor> lazy(a);
        DualSegmentTree<Masks> dual(n);
        for (int step = 0; step < 32; ++step) {
            int l = n ? step * 13 % n : 0;
            int r = min(n, l + (1 << (step / 4)));
            if (step % 4 == 3) l = 0, r = n;
            L mask(masks[step % 4]);
            lazy.apply(l, r, mask);
            dual.apply(l, r, mask);
            for (int i = l; i < r; ++i) {
                a[i].value ^= mask.value;
                tree.set(i, a[i]);
            }
            if (step % 5 == 0 && n) {
                a[l] = T(masks[step % 4], true);
                tree.set(l, a[l]);
                lazy.set(l, a[l]);
                dual.set(l, L(~a[l].value));
            }
            if (step % 8 != 7) continue;
            for (int i = 0; i <= n; ++i) {
                uint64_t expected = 0;
                for (int j = i; j <= n; ++j) {
                    assert(tree.query(i, j).value == expected);
                    assert(lazy.query(i, j).value == expected);
                    if (j < n) expected ^= a[j].value;
                }
                if (i < n) assert(dual[i].value == ~a[i].value);
            }
        }
    }
}

void single_bit_search_check() {
    using T = WordXor::T;
    for (uint64_t bit : {uint64_t(1), uint64_t(1) << 63}) {
        auto pred = [bit] {
            return [mask = make_unique<uint64_t>(bit)](const T &x) { return !(x.value & *mask); };
        };
        for (int n : {0, 1, 2, 3, 15, 16, 17, 1023, 1024, 1025, 65536}) {
            for (int k : {0, n / 2, max(0, n - 1), n}) {
                vector<T> values(n, T(UINT64_MAX ^ bit, true));
                if (k < n) values[k].value ^= bit;
                const SegmentTree<WordXor> plain(values);
                for (auto &x : values) x.value ^= bit;
                LazySegmentTree<WordXor> lazy(values);
                lazy.apply(0, n, WordXor::L(bit));
                for (int end : {0, n, n / 2, k, min(k + 1, n)}) {
                    int right = k < end ? n : k, left = k < end ? k + 1 : 0;
                    assert(plain.search_right(end, pred()) == right);
                    assert(plain.search_left(end, pred()) == left);
                    assert(lazy.search_right(end, pred()) == right);
                    assert(lazy.search_left(end, pred()) == left);
                }
            }
        }
    }
}

int main() {
    range_check();
    xor_check();
    single_bit_search_check();
    minimal_check();
    access_check();
    point_action_check();
    exhaustive_search_check();
    mixed_update_check();
    noncommutative_search_check();
    deferred_action_check();
    search_product_check<SegmentTree>();
    search_product_check<LazySegmentTree>();
}
