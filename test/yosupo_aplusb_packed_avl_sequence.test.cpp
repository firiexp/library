#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/ordered_set/packed_avl_sequence.cpp"

struct Affine {
    using U = unsigned long long;
    using T = array<U, 2>;
    using L = array<U, 2>;
    static T e() { return {0, 0}; }
    static T f(T a, T b) { return {a[0] + b[0], a[1] + b[1]}; }
    static T g(T a, L b) { return {a[0] * b[0] + b[1] * a[1], a[1]}; }
    static L h(L a, L b) { return {a[0] * b[0], a[1] * b[0] + b[1]}; }
};

struct RangeMin {
    using T = int;
    using L = int;
    static T e() { return INT_MAX; }
    static T f(T a, T b) { return min(a, b); }
    static T g(T, L x) { return x; }
    static L h(L, L y) { return y; }
};

inline void check_assignment() {
    vector<int> a(4096);
    iota(a.begin(), a.end(), 0);
    PackedAVLSequence<RangeMin> seq(a);
    const auto& view = seq;
    mt19937 rng(4219);
    for (int i = 0; i < 18000; ++i) {
        int n = a.size();
        int l = rng() % n, r = l + 1 + rng() % (n - l);
        if (i % 11 == 0) l = 0, r = n;
        if (i % 6 == 0) {
            seq.apply(l, r, -i);
            fill(a.begin() + l, a.begin() + r, -i);
        } else if (i % 6 <= 3) {
            seq.reverse(l, r);
            reverse(a.begin() + l, a.begin() + r);
        } else if (i % 6 == 4) {
            seq.insert(l, i);
            a.insert(a.begin() + l, i);
        } else {
            seq.erase(r - 1);
            a.erase(a.begin() + r - 1);
        }
        int x = rng() % a.size(), y = x + 1 + rng() % (a.size() - x);
        assert(view.fold(x, y) == *min_element(a.begin() + x, a.begin() + y));
        assert(view.fold(x, x) == INT_MAX);
    }
    assert(seq.to_vector() == a);
}

inline void check_boundaries() {
    using T = Affine::T;
    mt19937_64 rng(328123);
    for (int n : {2, 33, 63, 64, 65, 127, 128, 129, 255, 257, 4097}) {
        vector<T> a(n);
        for (auto &p : a) p = {rng(), 1};
        PackedAVLSequence<Affine> tr(a);
        const auto &view = tr;
        auto check = [&](int l, int r) {
            T sum{};
            for (int i = l; i < r; ++i) sum[0] += a[i][0], ++sum[1];
            assert(view.fold(l, r) == sum);
        };
        auto apply = [&](int l, int r) {
            T op{rng(), rng()};
            tr.apply(l, r, op);
            for (int i = l; i < r; ++i) a[i][0] = a[i][0] * op[0] + op[1];
        };
        auto turn = [&](int l, int r) {
            tr.reverse(l, r);
            reverse(a.begin() + l, a.begin() + r);
        };
        for (int it = 0; it < 300; ++it) {
            int l = rng() % (n / 2 + 1), r = n - rng() % (n / 2 + 1);
            if (it % 5 == 0) l = 0;
            if (it % 7 == 0) r = n;
            turn(l, r);
            apply(l / 2, (l + r) / 2);
            check((l + r) / 2, (r + n) / 2);
            apply((l + r) / 2, n);
            check(l / 2, (l + r) / 2);
            if (it % 2) turn(0, n);
            int k = it % 3 == 0 ? l : it % 3 == 1 ? r : (l + r) / 2;
            T x{rng(), 1};
            tr.insert(k, x);
            a.insert(a.begin() + k, x);
            check(k, k + 1);
            k = n - k;
            tr.erase(k);
            a.erase(a.begin() + k);
            turn(l, r);
            turn(l, r);
            assert(tr.size() == n);
            check(0, n);
            if (it % 5 == 0) assert(tr.to_vector() == a);
        }
        turn(0, n);
        turn(0, n - 1);
        while (!a.empty()) {
            int k = rng() % a.size();
            tr.erase(k);
            a.erase(a.begin() + k);
            if (a.size() < 130 || a.size() % 127 == 0) assert(tr.to_vector() == a);
        }
        assert(!tr.size() && tr.fold(0, 0) == Affine::e());
    }
}

int main() {
    check_boundaries();
    check_assignment();
    mt19937_64 rng(12345);
    using T = Affine::T;
    for (int n : {0, 1, 2, 63, 64, 65, 127, 128, 129, 1000, 4097}) {
        vector<T> a(n);
        for (auto& p : a) p = {rng(), 1};
        PackedAVLSequence<Affine> tr(a);
        if (n % 2) tr.reserve(n + 300);
        for (int it = 0; it < 5000; ++it) {
            int m = a.size(), op = m ? rng() % 6 : 0;
            int l = rng() % (m + 1), r = rng() % (m + 1);
            if (l > r) swap(l, r);
            if (it % 17 == 0) l = 0, r = m;
            if (op == 0) {
                int k = rng() % (m + 1);
                T value{rng(), 1};
                tr.insert(k, value);
                a.insert(a.begin() + k, value);
            } else if (op == 1) {
                int k = rng() % m;
                tr.erase(k);
                a.erase(a.begin() + k);
            } else if (op == 2) {
                tr.reverse(l, r);
                reverse(a.begin() + l, a.begin() + r);
            } else if (op == 3) {
                Affine::L change{rng() % 4, rng()};
                tr.apply(l, r, change);
                for (int i = l; i < r; ++i) a[i] = Affine::g(a[i], change);
            } else {
                T sum = Affine::e();
                for (int i = l; i < r; ++i) sum = Affine::f(sum, a[i]);
                assert(tr.fold(l, r) == sum);
            }
            assert(tr.size() == (int)a.size());
            if (it % 191 == 0) assert(tr.to_vector() == a);
        }
        assert(tr.to_vector() == a);
        while (tr.size()) {
            int k = rng() % tr.size();
            tr.erase(k);
            a.erase(a.begin() + k);
            if (tr.size() % 97 == 0) assert(tr.to_vector() == a);
        }
        assert(tr.fold(0, 0) == Affine::e());
        tr.insert(0, {3, 1});
        assert((tr.fold(0, 1) == T{3, 1}));
    }

    for (int n : {64, 65, 128, 129, 256}) {
        vector<T> a(n);
        for (auto& x : a) x = {rng(), 1};
        PackedAVLSequence<Affine> seq(a);
        const auto& view = seq;
        for (int i = 0; i < 24; ++i) {
            seq.apply(0, n, {3, 7});
            for (auto& x : a) x = Affine::g(x, {3, 7});
            seq.reverse(0, n);
            reverse(a.begin(), a.end());
            int k = i % 3 == 0 ? 0 : i % 3 == 1 ? n : n / 2;
            T value{rng(), 1};
            seq.insert(k, value);
            a.insert(a.begin() + k, value);
            seq.reverse(1, n);
            reverse(a.begin() + 1, a.begin() + n);
            seq.erase(n - k);
            a.erase(a.begin() + n - k);
            for (int l = 0; l < n; ++l) {
                T sum = Affine::e();
                for (int r = l; r < n; ++r) {
                    sum = Affine::f(sum, a[r]);
                    assert(view.fold(l, r + 1) == sum);
                }
            }
        }
        assert(seq.to_vector() == a);
    }

    PackedAVLSequence<Affine> tr;
    for (int i = 0; i < 100000; ++i) tr.insert(i, {1, 1});
    tr.apply(0, tr.size(), {2, 5});
    for (int i = 0; i < 50000; ++i) {
        int l = rng() % 50000, r = 50000 + rng() % 50000;
        tr.reverse(l, r);
    }
    assert((tr.fold(0, tr.size()) == T{700000, 100000}));
    for (auto p : tr.to_vector()) assert((p == T{7, 1}));
}
