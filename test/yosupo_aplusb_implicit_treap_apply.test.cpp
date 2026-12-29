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

inline void check_both(const ImplicitTreap<StringAffine> &tr, const string &expected, int l, int r) {
    auto [forward, backward] = tr.fold_both(l, r);
    string part = expected.substr(l, r - l);
    assert(forward == part);
    reverse(part.begin(), part.end());
    assert(backward == part);
    assert(tr.all_fold() == expected);
}

inline void check_vector(const ImplicitTreap<StringAffine> &tr, const string &expected) {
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
    for (int i = 0; i < 17; ++i) tr.push_back({i, 1});
    tr.reverse(0, tr.size());
    tr.apply(0, tr.size(), 2);
    tr.apply(0, tr.size(), -7);
    for (int i = 16; i >= 0; --i) {
        auto v = tr.erase(0);
        assert((v == CountedSum::T{i - 5, 1}));
        assert((tr.all_fold() == CountedSum::T{4 + i * (i - 1) / 2 - 5 * i, i + 1}));
    }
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
                size_t spare = tr.free_nodes.size();
                tr.insert(k, string(1, c));
                if (equal_priority) for (auto &a : tr.nodes) if (a.ch[0] != -1) a.pri = 0;
                expected.insert(expected.begin() + k, c);
                size_t added = tr.nodes.size() - tr.free_nodes.size() - (allocated - spare);
                assert(n == 0 ? added == 1 : added == 0 || added == 2);
                assert(tr.nodes.size() == allocated + (added > spare ? added - spare : 0));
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
            int total = 0, leaves = 0;
            vector<int> todo;
            if (!tr.empty()) todo.push_back(tr.root);
            for (int i = 0; i < (int)todo.size(); ++i) {
                int v = todo[i];
                assert(!seen[v]);
                seen[v] = true;
                const auto &node = tr.nodes[v];
                assert(node.lsz == (node.ch[0] == -1 ? 0 : tr.nodes[node.ch[0]].sz));
                assert((node.ch[0] == -1) == (node.ch[1] == -1));
                assert(node.sz > 0 && node.sz == (int)node.sum.size());
                assert(node.rsum == string(node.sum.rbegin(), node.sum.rend()));
                if (node.ch[0] == -1) {
                    assert(node.pri == ~0u);
                    total += node.sz;
                    ++leaves;
                } else {
                    assert(node.pri < ~0u);
                    assert(node.sz == node.lsz + tr.nodes[node.ch[1]].sz);
                }
                for (int child : tr.nodes[v].ch) {
                    if (child == -1) continue;
                    assert(tr.nodes[v].pri <= tr.nodes[child].pri);
                    todo.push_back(child);
                }
            }
            assert(total == tr.size());
            assert((int)todo.size() == (leaves ? 2 * leaves - 1 : 0));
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

template<class Tree>
inline vector<int> gaps(const Tree &tr) {
    vector<int> result(tr.size(), -1);
    auto dfs = [&](auto &self, int v, int begin, bool rev) -> void {
        const auto &p = tr.nodes[v];
        if (p.ch[0] == -1) return;
        rev ^= p.rev;
        int left = p.ch[rev], right = p.ch[!rev];
        assert(p.pri <= tr.nodes[left].pri && p.pri <= tr.nodes[right].pri);
        int mid = begin + tr.nodes[left].sz;
        result[mid] = v;
        self(self, left, begin, rev);
        self(self, right, mid, rev);
    };
    dfs(dfs, tr.root, 0, false);
    return result;
}

template<bool commutative>
inline void long_paths() {
    using Tree = ImplicitTreap<CountedSum, commutative>;
    using T = CountedSum::T;
    Tree tr;
    tr.rng_state = 0;
    vector<T> v;
    for (int i = 0; i < 6151; ++i) {
        v.push_back({i, 1});
        size_t before = tr.nodes.size();
        tr.push_back(v.back());
        for (size_t j = before; j < tr.nodes.size(); ++j)
            if (tr.nodes[j].ch[0] != -1) tr.nodes[j].pri = 0;
    }
    int depth = 0;
    for (int i = tr.root; i >= 0; i = tr.nodes[i].ch[1]) ++depth;
    assert(depth > 128);
    const Tree &view = tr;
    mt19937 rng(73);
    int n = v.size();
    for (int step = 0; step < 400; ++step) {
        int a = rng() % n, b = rng() % n;
        if (a > b) swap(a, b);
        ++b;
        if (!step) a = 1, b = n - 1;
        auto marks = gaps(view);
        auto flip = [&](int l, int r) { reverse(marks.begin() + l + 1, marks.begin() + r); };
        if (step % 4 == 0) {
            flip(a, b);
            tr.reverse(a, b);
            reverse(v.begin() + a, v.begin() + b);
        } else if (step % 4 == 1) {
            int k = rng() % (n - (b - a) + 1);
            tr.move_range(a, b, k);
            if (k != a) {
                int l = min(a, k), m = k < a ? a : b, r = max(b, k + (b - a));
                flip(l, m);
                flip(m, r);
                flip(l, r);
            }
            if (k < a) rotate(v.begin() + k, v.begin() + a, v.begin() + b);
            if (k > a) rotate(v.begin() + a, v.begin() + b, v.begin() + k + (b - a));
        } else if (step % 4 == 2) {
            tr.apply(a, b, 1);
            for (int i = a; i < b; ++i) ++v[i][0];
        } else {
            auto removed = tr.erase(a);
            assert(removed == v[a]);
            v.erase(v.begin() + a);
            tr.insert(b - 1, removed);
            v.insert(v.begin() + b - 1, removed);
        }
        if (step % 4 != 3) assert(marks == gaps(view));
        T expected{0, 0};
        for (int i = a; i < b; ++i) expected = CountedSum::f(expected, v[i]);
        assert(view.fold(a, b) == expected);
        assert(view.fold_both(a, b) == make_pair(expected, expected));
        assert(view.get(b - 1) == v[b - 1]);
        if (step % 10 == 0) {
            auto snapshot = tr.nodes;
            assert(view.to_vector() == v);
            auto test = [&](const T &x) { return x[1] <= b - a; };
            assert(view.search_right(a, test) == b);
            assert(view.search_left(b, test) == a);
            assert(snapshot.size() == tr.nodes.size());
            for (size_t j = 0; j < snapshot.size(); ++j) {
                const auto &p = snapshot[j], &q = tr.nodes[j];
                assert(p.ch[0] == q.ch[0] && p.ch[1] == q.ch[1] && p.sz == q.sz && p.lsz == q.lsz);
                assert(p.pri == q.pri && p.rev == q.rev && p.sum == q.sum);
                assert(p.lazy == q.lazy && p.dirty == q.dirty);
                if constexpr (!commutative) assert(p.rsum == q.rsum);
            }
        }
    }
}

inline void ordered_blocks() {
    mt19937 rng(309392);
    for (int n : {31, 32, 33, 85, 129, 257, 738}) {
        string s(n, 'a');
        ImplicitTreap<StringAffine> tr;
        for (int i = 0; i < n; ++i) {
            s[i] = rng() % 128;
            tr.push_back(string(1, s[i]));
        }
        for (int step = 0; step < 1600; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            if (step % 9 == 0) l = 0;
            if (step % 11 == 0) r = n;
            if (step % 5 == 0) {
                tr.reverse(l, r);
                reverse(s.begin() + l, s.begin() + r);
            } else if (step % 5 == 1) {
                int k = rng() % (n - r + l + 1);
                tr.move_range(l, r, k);
                if (k < l) rotate(s.begin() + k, s.begin() + l, s.begin() + r);
                else if (k > l) rotate(s.begin() + l, s.begin() + r, s.begin() + k + (r - l));
            } else if (step % 5 == 2) {
                int i = rng() % n;
                auto removed = tr.erase(i);
                assert(removed == s.substr(i, 1));
                s.erase(i, 1);
                int k = rng() % n;
                tr.insert(k, removed);
                s.insert(k, removed);
            } else {
                StringAffine::L f{int(rng() % 128), int(rng() % 128)};
                tr.apply(l, r, f);
                s.replace(l, r - l, StringAffine::g(s.substr(l, r - l), f));
            }
            int a = rng() % n, b = int(rng() % n) + 1;
            if (a > b) swap(a, b);
            const auto &view = tr;
            assert(view.get(a) == s.substr(a, 1));
            assert(view.fold(a, b) == s.substr(a, b - a));
            assert(view.all_fold() == s);
            check_both(tr, s, a, b);
            if (step % 73 == 0) check_vector(tr, s);
        }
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

template<bool commutative>
inline void strided_updates() {
    using Tree = ImplicitTreap<CountedSum, commutative>;
    using T = CountedSum::T;
    for (int stride : {11, 12, 13, 32, 35, 36, 37, 40, 72}) {
        int n = stride * 131;
        vector<T> v(n + 1), expected(n + 1);
        Tree tr;
        tr.push_back({0, 1});
        expected[0] = v[0] = {0, 1};
        for (int i = 0; i < n; ++i) {
            int r = i % stride, q = i / stride;
            expected[1 + r * 131 + q] = v[i + 1] = {i + 1, 1};
            tr.insert((r + 1) * (q + 1), v[i + 1]);
        }
        assert(tr.to_vector() == expected);
        auto in_order = gaps(Tree(v)), reordered = gaps(tr);
        for (int i = 0; i < n; ++i)
            assert((in_order[1 + i] < 0) == (reordered[1 + i % stride * 131 + i / stride] < 0));
        for (int i = 0; i < n; i += 131) {
            tr.apply(i + 1, i + 132, i - 9);
            for (int j = i + 1; j < i + 132; ++j) expected[j][0] += i - 9;
        }
        tr.reverse(1, n + 1);
        reverse(expected.begin() + 1, expected.end());
        assert(tr.to_vector() == expected);
        for (int i = n; i >= 0; --i) {
            T x = tr.pop_back();
            assert(x == expected[i]);
        }
        assert(tr.empty());
    }
}

int main() {
    strided_updates<true>();
    strided_updates<false>();
    long_paths<true>();
    long_paths<false>();
    ordered_blocks();
    delayed_operations();
    static_assert(sizeof(ImplicitTreap<CountedSum, true>::Node) < sizeof(ImplicitTreap<CountedSum>::Node));
    move_boundaries();
    mixed_operations();
    leaf_application<false>();
    leaf_application<true>();
    whole_and_empty_ranges();
    insertion_and_erasure();
}
