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

int main() {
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
