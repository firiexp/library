#define STANDALONE

#include <algorithm>
#include <array>
#include <cassert>
#include <initializer_list>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/ordered_set/implicit_treap.cpp"

struct StringAffine {
    using T = string;
    using L = array<int, 2>;
    static T f(const T &a, const T &b) { return a + b; }
    static T g(T a, L x) {
        for (char &c : a) c = ((unsigned char)c * x[0] + x[1]) % 128;
        return a;
    }
    static L h(L a, L b) { return {a[0] * b[0] % 128, (a[1] * b[0] + b[1]) % 128}; }
    static T e() { return ""; }
    static L l() { return {1, 0}; }
};

inline void check_both(ImplicitTreap<StringAffine> &tr, const string &expected, int l, int r) {
    auto [forward, backward] = tr.fold_both(l, r);
    string part = expected.substr(l, r - l);
    assert(forward == part);
    reverse(part.begin(), part.end());
    assert(backward == part);
    assert(tr.all_fold() == expected);
}

inline void check_vector(ImplicitTreap<StringAffine> &tr, const string &expected) {
    vector<string> oracle;
    for (char c : expected) oracle.emplace_back(1, c);
    int root = tr.root;
    auto count = tr.nodes.size(), capacity = tr.nodes.capacity();
    assert(tr.to_vector() == oracle);
    assert(tr.to_vector() == oracle);
    assert(tr.root == root);
    assert(tr.nodes.size() == count && tr.nodes.capacity() == capacity);
    assert(tr.all_fold() == expected);
    for (int i = 0; i < tr.size(); ++i) assert(tr.get(i) == oracle[i]);
}

inline void check_move(ImplicitTreap<StringAffine> &tr, string &expected, int l, int r, int k) {
    auto count = tr.nodes.size(), capacity = tr.nodes.capacity();
    auto free_nodes = tr.free_nodes;
    auto rng_state = tr.rng_state;
    tr.move_range(l, r, k);
    string part = expected.substr(l, r - l);
    expected.erase(l, r - l);
    expected.insert(k, part);
    assert(tr.nodes.size() == count && tr.nodes.capacity() == capacity);
    assert(tr.free_nodes == free_nodes && tr.rng_state == rng_state);
    assert(tr.size() == (int)expected.size() && tr.all_fold() == expected);
}

inline void move_boundaries() {
    for (int n = 0; n <= 8; ++n) {
        vector<string> values;
        for (int i = 0; i < n; ++i) values.emplace_back(1, 'a' + i);
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
            for (int k = 0; k <= n - (r - l); ++k) {
                ImplicitTreap<StringAffine> tr(values);
                string expected;
                for (const auto &value : values) expected += value;
                tr.reverse(0, n);
                reverse(expected.begin(), expected.end());
                tr.apply(0, n, {3, 7});
                expected = StringAffine::g(expected, {3, 7});
                tr.apply(l, r, {5, 11});
                expected.replace(l, r - l, StringAffine::g(expected.substr(l, r - l), {5, 11}));
                tr.reverse(l, r);
                reverse(expected.begin() + l, expected.begin() + r);
                string before = expected;
                check_move(tr, expected, l, r, k);
                for (int begin = 0; begin <= n; ++begin) for (int end = begin; end <= n; ++end) {
                    check_both(tr, expected, begin, end);
                    assert(tr.fold(begin, end) == expected.substr(begin, end - begin));
                }
                check_vector(tr, expected);
                check_move(tr, expected, k, k + r - l, l);
                assert(expected == before);
                check_vector(tr, expected);
            }
        }
    }
}

inline void mixed_operations() {
    mt19937 rng(198), ranges(797);
    for (int initial = 0; initial <= 70; ++initial) {
        string expected(initial, '\0');
        for (char &c : expected) c = rng() % 128;
        vector<string> values;
        for (char c : expected) values.emplace_back(1, c);
        ImplicitTreap<StringAffine> tr(values);
        check_vector(tr, expected);
        for (int step = 0; step < 1000; ++step) {
            int n = expected.size();
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (step % 11 == 0) l = 0, r = n;
            int op = rng() % 7;
            if (op == 0 && n < 100) {
                char c = rng() % 128;
                tr.insert(l, string(1, c));
                expected.insert(expected.begin() + l, c);
            } else if (op == 1 && n) {
                int k = rng() % n;
                auto removed = tr.erase(k);
                assert(removed == expected.substr(k, 1));
                expected.erase(k, 1);
            } else if (op == 2 && n) {
                int k = rng() % n;
                char c = rng() % 128;
                tr.set(k, string(1, c));
                expected[k] = c;
            } else if (op == 3) {
                tr.reverse(l, r);
                reverse(expected.begin() + l, expected.begin() + r);
            } else if (op == 4) {
                check_move(tr, expected, l, r, rng() % (n - (r - l) + 1));
            } else {
                for (int repeat = 0; repeat < 2; ++repeat) {
                    StringAffine::L x{int(rng() % 128), int(rng() % 128)};
                    auto count = tr.nodes.size(), capacity = tr.nodes.capacity();
                    int root = tr.root;
                    tr.apply(l, r, x);
                    for (int i = l; i < r; ++i) expected[i] = ((unsigned char)expected[i] * x[0] + x[1]) % 128;
                    assert(tr.nodes.size() == count && tr.nodes.capacity() == capacity);
                    assert(tr.root == root);
                    assert(tr.all_fold() == expected);
                }
            }
            assert(tr.size() == (int)expected.size());
            assert(tr.all_fold() == expected);
            for (int repeat = 0; repeat < 4; ++repeat) {
                int a = ranges() % (tr.size() + 1), b = ranges() % (tr.size() + 1);
                check_both(tr, expected, min(a, b), max(a, b));
            }
            if (step % 17 == 0) check_vector(tr, expected);
            if (step % 7 == 0) {
                n = expected.size();
                l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                assert(tr.fold(l, r) == expected.substr(l, r - l));
            }
        }
        for (int i = 0; i <= tr.size(); ++i) {
            for (int j = i; j <= tr.size(); ++j) {
                assert(tr.fold(i, j) == expected.substr(i, j - i));
            }
        }
        while (!expected.empty()) {
            auto first = tr.pop_front();
            assert(first == expected.substr(0, 1));
            expected.erase(expected.begin());
        }
        tr.apply(0, 0, {0, 42});
        assert(tr.all_fold().empty());
        check_vector(tr, expected);
    }
}

struct CountedSum {
    using T = array<long long, 2>;
    using L = long long;
    static inline int calls = 0;
    static T f(T a, T b) { ++calls; return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L x) { ++calls; return {a[0] + a[1] * x, a[1]}; }
    static L h(L a, L b) { ++calls; return a + b; }
    static T e() { return {0, 0}; }
    static L l() { return 0; }
};

template<bool commutative>
inline void leaf_application() {
    ImplicitTreap<CountedSum, commutative> tr(vector<CountedSum::T>{ {2, 1}});
    CountedSum::calls = 0;
    tr.apply(0, 1, 3);
    assert(CountedSum::calls == 1);
    tr.reverse(0, 1);
    tr.push_back({7, 1});
    tr.reverse(0, 2);
    assert((tr.to_vector() == vector<CountedSum::T>{ {7, 1}, {5, 1}}));
    tr.apply(0, 2, 4);
    CountedSum::T total{20, 2}, last{9, 1};
    assert(tr.fold_both(0, 2) == make_pair(total, total));
    assert(tr.fold_both(1, 2) == make_pair(last, last));
    assert(tr.fold_both(1, 1) == make_pair(CountedSum::e(), CountedSum::e()));
    auto first = tr.pop_front();
    assert((first == CountedSum::T{11, 1}));
    assert((tr.all_fold() == CountedSum::T{9, 1}));
}

inline void whole_and_empty_ranges() {
    constexpr int n = 100000;
    ImplicitTreap<CountedSum> tr(vector<CountedSum::T>(n, {0, 1}));
    for (int i = 0; i < 1000; ++i) {
        CountedSum::calls = 0;
        tr.apply(0, n, 1);
        assert(CountedSum::calls <= 4);
        assert(tr.all_fold()[0] == 1LL * (i + 1) * n);
        for (int k : {0, n / 2, n}) {
            CountedSum::calls = 0;
            tr.apply(k, k, 7);
            assert(CountedSum::calls == 0);
        }
    }
}

inline void insertion_and_erasure() {
    mt19937 rng(254);
    for (bool equal_priority : {false, true}) {
        ImplicitTreap<StringAffine> tr;
        if (equal_priority) tr.rng_state = 0;
        string expected;
        for (int step = 0; step < 800; ++step) {
            int n = expected.size();
            if (n) {
                tr.reverse(0, n);
                reverse(expected.begin(), expected.end());
                StringAffine::L x{int(rng() % 128), int(rng() % 128)};
                tr.apply(0, n, x);
                expected = StringAffine::g(expected, x);
            }
            if (step < 256 || (step < 544 && step % 2 == 0)) {
                int k = step % 3 == 0 ? 0 : step % 3 == 1 ? n : rng() % (n + 1);
                char c = rng() % 128;
                auto allocated = tr.nodes.size();
                bool reuse = !tr.free_nodes.empty();
                tr.insert(k, string(1, c));
                expected.insert(expected.begin() + k, c);
                assert(tr.nodes.size() == allocated + !reuse);
            } else if (n) {
                int k = step % 3 == 0 ? 0 : step % 3 == 1 ? n - 1 : rng() % n;
                auto removed = tr.erase(k);
                assert(removed == expected.substr(k, 1));
                expected.erase(k, 1);
            }
            assert(tr.all_fold() == expected);
            assert(tr.size() == (int)expected.size());
            if (step % 13 == 0) check_vector(tr, expected);
            vector<bool> seen(tr.nodes.size());
            vector<int> todo;
            if (!tr.empty()) todo.push_back(tr.root);
            for (int i = 0; i < (int)todo.size(); ++i) {
                int v = todo[i];
                assert(!seen[v]);
                seen[v] = true;
                const auto &node = tr.nodes[v];
                assert(node.lsz == (node.l == -1 ? 0 : tr.nodes[node.l].sz));
                assert(node.sz == node.lsz + 1 + (node.r == -1 ? 0 : tr.nodes[node.r].sz));
                for (int child : {tr.nodes[v].l, tr.nodes[v].r}) {
                    if (child == -1) continue;
                    assert(tr.nodes[v].pri <= tr.nodes[child].pri);
                    todo.push_back(child);
                }
            }
            assert(todo.size() == expected.size());
            for (int v : tr.free_nodes) {
                assert(!seen[v]);
                seen[v] = true;
            }
            assert(count(seen.begin(), seen.end(), true) == (int)tr.nodes.size());
        }
        assert(tr.empty());
        tr.push_back("a");
        tr.push_front("b");
        auto back = tr.pop_back();
        auto front = tr.pop_front();
        assert(back == "a");
        assert(front == "b");
    }
}

inline void delayed_operations() {
    mt19937 rng(9876);
    for (int n : {1, 2, 31, 32, 33, 255, 514}) {
        vector<CountedSum::T> v(n);
        for (int i = 0; i < n; ++i) v[i] = {i, 1};
        ImplicitTreap<CountedSum, true> tr(v);
        for (int step = 0; step < 3500; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (r < l) swap(l, r);
            if (step % 9 == 0) l = 0, r = n;
            if (step % 4 == 0 || step % 4 == 1) {
                tr.reverse(l, r);
                reverse(v.begin() + l, v.begin() + r);
            } else if (step % 4 == 2) {
                long long delta = int(rng() % 100) - 50;
                tr.apply(l, r, delta);
                for (int i = l; i < r; ++i) v[i][0] += delta;
            } else {
                int k = rng() % (n - r + l + 1);
                tr.move_range(l, r, k);
                if (k < l) rotate(v.begin() + k, v.begin() + l, v.begin() + r);
                else if (k > l) rotate(v.begin() + l, v.begin() + r, v.begin() + (k + r - l));
            }
            if (step % 37 == 0) {
                int i = rng() % n;
                auto x = tr.erase(i);
                assert(x == v[i]);
                tr.insert(i, x);
                assert(v[i] == tr.get(i));
                CountedSum::T expected = {0, 0};
                for (int j = l; j < r; ++j) expected = CountedSum::f(expected, v[j]);
                assert(tr.fold(l, r) == expected);
            }
        }
        assert(tr.to_vector() == v);
    }
}

int main() {
    delayed_operations();
    static_assert(sizeof(ImplicitTreap<CountedSum, true>::Node) < sizeof(ImplicitTreap<CountedSum>::Node));
    move_boundaries();
    mixed_operations();
    leaf_application<false>();
    leaf_application<true>();
    whole_and_empty_ranges();
    insertion_and_erasure();
}
