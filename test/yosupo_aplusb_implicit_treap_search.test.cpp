#define STANDALONE

#include <algorithm>
#include <array>
#include <cassert>
#include <initializer_list>
#include <numeric>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/ordered_set/implicit_treap.cpp"

struct SumAffine {
    using T = array<long long, 2>;
    using L = array<long long, 2>;
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L x) { return {a[0] * x[0] + a[1] * x[1], a[1]}; }
    static L h(L a, L b) { return {a[0] * b[0], a[1] * b[0] + b[1]}; }
    static T e() { return {0, 0}; }
    static L l() { return {1, 0}; }
};

inline void sum_queries() {
    mt19937 rng(207);
    for (int tc = 0; tc < 65; ++tc) {
        int initial = tc <= 60 ? tc : 1 << (tc - 52);
        vector<long long> expected(initial);
        vector<SumAffine::T> values;
        for (auto &x : expected) {
            x = rng() % 10;
            values.push_back({x, 1});
        }
        ImplicitTreap<SumAffine, true> tr(values);
        for (int step = 0; step < 600; ++step) {
            int n = expected.size();
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            int op = rng() % 7;
            long long x = rng() % 10;
            if (op == 0 && n < initial + 80) {
                tr.insert(l, {x, 1});
                expected.insert(expected.begin() + l, x);
            } else if (op == 1 && n) {
                int k = rng() % n;
                auto removed = tr.erase(k);
                assert(removed[0] == expected[k]);
                expected.erase(expected.begin() + k);
            } else if (op == 2 && n) {
                int k = rng() % n;
                tr.set(k, {x, 1});
                expected[k] = x;
            } else if (op == 3) {
                tr.reverse(l, r);
                reverse(expected.begin() + l, expected.begin() + r);
            } else if (op == 6) {
                int k = rng() % (n - (r - l) + 1);
                tr.move_range(l, r, k);
                vector<long long> part(expected.begin() + l, expected.begin() + r);
                expected.erase(expected.begin() + l, expected.begin() + r);
                expected.insert(expected.begin() + k, part.begin(), part.end());
            } else {
                if (op == 5) l = 0, r = n;
                long long a = rng() % 2;
                tr.apply(l, r, {a, x});
                for (int i = l; i < r; ++i) expected[i] = a * expected[i] + x;
            }
            n = expected.size();
            long long total = accumulate(expected.begin(), expected.end(), 0LL);
            auto count = tr.nodes.size(), capacity = tr.nodes.capacity(), free_count = tr.free_nodes.size();
            int root = tr.root;
            for (long long limit : {0LL, (long long)(rng() % 200), total}) {
                auto cond = [&](SumAffine::T x) { return x[0] <= limit; };
                for (int k : {0, int(rng() % (n + 1)), n}) {
                    int right = k, left = k;
                    long long sum = 0;
                    while (right < n && sum + expected[right] <= limit) sum += expected[right++];
                    sum = 0;
                    while (left > 0 && expected[left - 1] + sum <= limit) sum += expected[--left];
                    assert(tr.search_right(k, cond) == right);
                    assert(tr.search_left(k, cond) == left);
                }
            }
            assert(tr.nodes.size() == count && tr.nodes.capacity() == capacity);
            assert(tr.free_nodes.size() == free_count && tr.root == root);
            assert(tr.size() == n && tr.all_fold()[0] == total);
            if (step % 71 == 0) {
                vector<SumAffine::T> v;
                for (auto value : expected) v.push_back({value, 1});
                assert(tr.to_vector() == v);
                for (int i = 0; i < n; ++i) assert(tr.get(i) == v[i]);
            }
        }
    }
}

inline void packed_ranges() {
    using T = SumAffine::T;
    mt19937 rng(726);
    for (int n : {1, 2, 31, 32, 33, 128, 257, 2048}) {
        vector<T> a;
        ImplicitTreap<SumAffine, true> tr;
        for (int i = 0; i < n; ++i) {
            a.push_back({i, 1});
            tr.push_back(a.back());
        }
        for (int step = 0; step < 2000; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (step % 5 == 0) l = 0;
            if (step % 7 == 0) r = n;
            T x{(int)(rng() & 1), (int)(rng() % 100)};
            tr.apply(l, r, x);
            for (int i = l; i < r; ++i) a[i][0] = x[0] * a[i][0] + x[1];
            tr.reverse(0, n);
            reverse(a.begin(), a.end());
            if (step % 2) {
                tr.reverse(l, r);
                reverse(a.begin() + l, a.begin() + r);
            } else {
                int k = rng() % (n - (r - l) + 1);
                tr.move_range(l, r, k);
                if (k < l) rotate(a.begin() + k, a.begin() + l, a.begin() + r);
                else rotate(a.begin() + l, a.begin() + r, a.begin() + k + (r - l));
            }
            T value = accumulate(a.begin() + l, a.begin() + r, SumAffine::e(), SumAffine::f);
            assert(tr.fold_both(l, r) == make_pair(value, value));
            int k = rng() % n;
            assert(tr.get(k) == a[k]);
            if (step % 23 == 0) {
                auto removed = tr.erase(k);
                assert(removed == a[k]);
                tr.insert(k, a[k]);
                auto copy = tr;
                assert(copy.to_vector() == a);
            }
        }
        while (!a.empty()) {
            auto x = tr.pop_back();
            assert(x == a.back());
            a.pop_back();
        }
        assert(tr.empty() && tr.to_vector().empty());
        assert(tr.free_nodes.size() == tr.nodes.size());
    }
}

struct StringMap {
    using T = string;
    using L = array<int, 3>;
    static T f(const T &a, const T &b) { return a + b; }
    static T g(T a, L x) {
        for (char &c : a) c = 'a' + x[c - 'a'];
        return a;
    }
    static L h(L a, L b) { return {b[a[0]], b[a[1]], b[a[2]]}; }
    static T e() { return ""; }
    static L l() { return {0, 1, 2}; }
};

inline void noncommutative_queries() {
    mt19937 rng(208);
    for (int initial = 0; initial <= 40; ++initial) {
        string expected(initial, 'a');
        vector<string> values;
        for (char &c : expected) {
            c += rng() % 3;
            values.emplace_back(1, c);
        }
        ImplicitTreap<StringMap> tr(values);
        for (int step = 0; step < 500; ++step) {
            int n = expected.size();
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            int op = rng() % 7;
            char c = 'a' + rng() % 3;
            if (op == 0 && n < 60) {
                tr.insert(l, string(1, c));
                expected.insert(expected.begin() + l, c);
            } else if (op == 1 && n) {
                int k = rng() % n;
                auto removed = tr.erase(k);
                assert(removed == expected.substr(k, 1));
                expected.erase(k, 1);
            } else if (op == 2 && n) {
                int k = rng() % n;
                tr.set(k, string(1, c));
                expected[k] = c;
            } else if (op == 3) {
                tr.reverse(l, r);
                reverse(expected.begin() + l, expected.begin() + r);
            } else if (op == 6) {
                int k = rng() % (n - (r - l) + 1);
                tr.move_range(l, r, k);
                string part = expected.substr(l, r - l);
                expected.erase(l, r - l);
                expected.insert(k, part);
            } else {
                if (op == 5) l = 0, r = n;
                StringMap::L map{int(rng() % 3), int(rng() % 3), int(rng() % 3)};
                tr.apply(l, r, map);
                for (int i = l; i < r; ++i) expected[i] = 'a' + map[expected[i] - 'a'];
            }
            n = expected.size();
            string forbidden(2, 'a');
            for (char &x : forbidden) x += rng() % 3;
            int limit = rng() % (n + 1);
            auto cond = [&](const string &s) {
                return (int)s.size() <= limit && s.find(forbidden) == string::npos;
            };
            auto count = tr.nodes.size();
            for (int k = 0; k <= n; ++k) {
                int right = k, left = k;
                while (right < n && cond(expected.substr(k, right + 1 - k))) ++right;
                while (left > 0 && cond(expected.substr(left - 1, k - left + 1))) --left;
                assert(tr.search_right(k, cond) == right);
                assert(tr.search_left(k, cond) == left);
            }
            assert(tr.nodes.size() == count);
            assert(tr.all_fold() == expected);
        }
    }
}

inline void whole_ranges() {
    constexpr int n = 100000;
    ImplicitTreap<SumAffine, true> tr(vector<SumAffine::T>(n, {1, 1}));
    tr.apply(0, n, {0, 7});
    tr.reverse(0, n);
    int calls = 0;
    auto all = [&](SumAffine::T x) { ++calls; return x[0] <= 7LL * n; };
    assert(tr.search_right(0, all) == n && calls == 1);
    calls = 0;
    assert(tr.search_left(n, all) == 0 && calls == 1);
    calls = 0;
    assert(tr.search_right(n, all) == n && calls == 0);
    assert(tr.search_left(0, all) == 0 && calls == 0);
    auto empty_only = [](SumAffine::T x) { return x[0] == 0; };
    for (int k : {0, 1, n / 2, n - 1, n}) {
        assert(tr.search_right(k, empty_only) == k);
        assert(tr.search_left(k, empty_only) == k);
    }
}

int main() {
    sum_queries();
    packed_ranges();
    noncommutative_queries();
    whole_ranges();
}
