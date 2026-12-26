#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint_base.cpp"
#include "../datastructure/segmenttree/binaryindexedtree.cpp"

template<class T>
void check(const vector<T> &a) {
    auto before = a;
    const BIT<T> bit(a);
    assert(bit.size() == (int)a.size());
    BIT<T> reference(a.size());
    for (int i = 0; i < (int)a.size(); ++i) reference.add(i, a[i]);
    T sum = 0;
    for (int i = 0; i <= (int)a.size(); ++i) {
        assert(bit.sum(i) == sum);
        assert(bit.sum(i) == reference.sum(i));
        T range_sum = 0;
        for (int j = i; j <= (int)a.size(); ++j) {
            assert(bit.sum(i, j) == range_sum);
            if (j < (int)a.size()) range_sum += a[j];
        }
        if (i < (int)a.size()) sum += a[i];
    }
    for (int i = 0; i < (int)a.size(); ++i) {
        assert(bit.get(i) == a[i] && bit[i] == a[i]);
    }
    BIT<T> mutable_bit(a);
    for (int i = 0; i < (int)a.size(); ++i) {
        T next = a[i] + T(3);
        mutable_bit.set(i, next);
        assert(mutable_bit.get(i) == next);
        mutable_bit.set(i, a[i]);
    }
    assert(a == before);
}

int main() {
    const BIT<long long> empty;
    assert(empty.size() == 0 && empty.sum(0) == 0 && empty.sum(0, 0) == 0);
    assert(empty.lower_bound(0) == 0 && empty.lower_bound(1) == 0);
    for (int n = 0, count = 1; n <= 8; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            vector<long long> a(n);
            int x = mask;
            for (auto &v : a) v = x % 3 - 1, x /= 3;
            check(a);
            for (auto &v : a) ++v;
            const BIT<long long> bit(a);
            for (long long target = -1; target <= 2 * n + 1; ++target) {
                int expected = 0;
                if (target > 0) {
                    long long sum = 0;
                    while (expected < n && sum + a[expected] < target) sum += a[expected++];
                }
                assert(bit.lower_bound(target) == expected);
            }
        }
    }
    mt19937 rng(98);
    for (int n = 0; n <= 32; ++n) {
        BIT<long long> diff(n);
        vector<long long> a(n);
        for (int l = 0; l <= n; ++l) {
            for (int r = 0; r <= n; ++r) {
                int x = int(rng() % 201) - 100;
                diff.add_difference(l, r, x);
                for (int i = l; i < r; ++i) a[i] += x;
                for (int i = 0; i < n; ++i) assert(diff.sum(i + 1) == a[i]);
            }
        }
    }
    for (int tc = 0; tc < 200; ++tc) {
        int n = 1 + rng() % 100;
        vector<long long> a(n);
        for (auto &v : a) v = int(rng() % 201) - 100;
        check(a);
        vector<modint<998244353>> modular(a.begin(), a.end());
        check(modular);
        BIT<long long> bit(a);
        for (int q = 0; q < 100; ++q) {
            int i = rng() % n, delta = int(rng() % 201) - 100;
            a[i] += delta;
            bit.add(i, delta);
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            assert(bit.sum(l, r) == accumulate(a.begin() + l, a.begin() + r, 0LL));
            long long sum = 0;
            for (int k = 0; k <= n; ++k) {
                assert(bit.sum(k) == sum);
                if (k < n) sum += a[k];
            }
        }
    }
}
