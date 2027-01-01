#define STANDALONE

#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <utility>
#include <variant>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/ordered_set/top_k_sum.cpp"

template<bool Largest>
inline ll brute_sum_topk(const vector<ll>& a, int k) {
    if (k <= 0) return 0;
    vector<ll> b = a;
    sort(b.begin(), b.end());
    if constexpr (Largest) reverse(b.begin(), b.end());
    k = min(k, (int)b.size());
    return accumulate(b.begin(), b.begin() + k, 0LL);
}

template<bool Largest>
inline ll brute_kth(const vector<ll>& a, int k) {
    vector<ll> b = a;
    sort(b.begin(), b.end());
    if constexpr (Largest) reverse(b.begin(), b.end());
    return b[k - 1];
}

template<bool Largest>
inline void verify_one(const vector<ll>& cur, const TopKSum<ll, ll, Largest>& ds) {
    assert(ds.size() == (int)cur.size());
    assert(ds.empty() == cur.empty());
    assert(ds.total_sum() == accumulate(cur.begin(), cur.end(), 0LL));
    assert(ds.sum_topk() == brute_sum_topk<Largest>(cur, ds.k()));
    if (ds.has_kth()) {
        assert(ds.kth() == brute_kth<Largest>(cur, ds.k()));
    } else {
        assert(ds.k() <= 0 || ds.k() > (int)cur.size());
    }
}

inline void random_check() {
    mt19937 rng(0);
    for (int tc = 0; tc < 300; ++tc) {
        TopKSum<ll, ll, true> largest(0);
        TopKSum<ll, ll, false> smallest(0);
        vector<ll> cur;

        for (int step = 0; step < 200; ++step) {
            int op = rng() % 4;
            if (op <= 1) {
                ll x = (int)(rng() % 17) - 8;
                largest.insert(x);
                smallest.insert(x);
                cur.push_back(x);
            } else if (op == 2) {
                ll x = (int)(rng() % 17) - 8;
                bool ok1 = largest.erase_one(x);
                bool ok2 = smallest.erase_one(x);
                auto it = find(cur.begin(), cur.end(), x);
                bool ok3 = it != cur.end();
                if (ok3) cur.erase(it);
                assert(ok1 == ok2);
                assert(ok2 == ok3);
            } else {
                int new_k = rng() % 12;
                largest.set_k(new_k);
                smallest.set_k(new_k);
            }
            verify_one<true>(cur, largest);
            verify_one<false>(cur, smallest);
        }
    }
}

inline void sliding_window_check() {
    mt19937 rng(1);
    for (int tc = 0; tc < 100; ++tc) {
        int n = rng() % 80 + 1;
        int m = rng() % n + 1;
        int k = rng() % (m + 2);
        vector<ll> a(n);
        for (ll& x : a) x = (int)(rng() % 31) - 15;

        TopKSum<ll, ll, false> ds(k);
        vector<ll> got;
        for (int i = 0; i < n; ++i) {
            ds.insert(a[i]);
            if (i >= m) ds.erase_one(a[i - m]);
            if (i >= m - 1) {
                vector<ll> cur(a.begin() + (i + 1 - m), a.begin() + (i + 1));
                got.push_back(ds.sum_topk());
                assert(got.back() == brute_sum_topk<false>(cur, k));
            }
        }
    }
}

template<class T, bool Largest>
inline void check_limits() {
    using Wide = __int128_t;
    TopKSum<T, Wide, Largest> top;
    const T lo = numeric_limits<T>::lowest(), hi = numeric_limits<T>::max();
    vector<T> values;
    for (int i = 0; i < 768; ++i) {
        T x = i % 3 ? (i % 2 ? hi : lo) : T(i / 3);
        top.insert(x);
        values.push_back(x);
    }
    sort(values.begin(), values.end());
    if constexpr (Largest) reverse(values.begin(), values.end());
    for (int k : {0, 1, 2, 85, 123, 126, 511, 512, 513, 767, 768, 769, numeric_limits<int>::max()}) {
        top.set_k(k);
        int cnt = min(int(values.size()), k);
        assert(top.sum_topk() == accumulate(values.begin(), values.begin() + cnt, Wide(0)));
        assert(top.total_sum() == accumulate(values.begin(), values.end(), Wide(0)));
        assert(top.has_kth() == (k > 0 && k <= int(values.size())));
        if (top.has_kth()) assert(top.kth() == values[k - 1]);
    }
    top.set_k(100);
    Wide sum = top.total_sum();
    for (T x : values) {
        bool erased = top.erase_one(x);
        sum -= Wide(x);
        assert(erased && top.total_sum() == sum);
    }
    assert(top.empty() && top.sum_topk() == 0 && !top.has_kth());
    bool erased = top.erase_one(hi);
    assert(!erased);
}

struct Key {
    int value;
    explicit Key(int x) : value(x) {}
    Key(const Key&) = default;
    Key& operator=(const Key&) = default;
    Key(Key&&) = delete;
    Key& operator=(Key&&) = delete;
    bool operator>(const Key& other) const { return value > other.value; }
};

struct Sum {
    ll value = 0;
    Sum() = default;
    explicit Sum(int x) : value(x) {}
    explicit Sum(const Key& key) : value(key.value) {}
    void operator+=(Sum b) { value += b.value; }
    void operator-=(Sum b) { value -= b.value; }
    Sum operator*(int n) const {
        Sum result = *this;
        result.value *= n;
        return result;
    }
};

static_assert(is_nothrow_move_constructible_v<TopKSum<int>>);
static_assert(is_nothrow_swappable_v<TopKSum<int>>);
static_assert(!is_nothrow_move_constructible_v<TopKSum<Key, Sum>>);

inline void check_key() {
    TopKSum<Key, Sum> top(1);
    for (int i = 0; i < 10000; ++i) top.insert(Key(-3));
    for (int i = 0; i < 100; ++i) top.insert(Key(i));
    top.set_k(120);
    assert(top.kth().value == -3 && top.sum_topk().value == 4950 - 60);
    for (int k : {1, 2, 1, 2, 120, 10100, 120}) {
        top.set_k(k);
        assert(top.kth().value == (k > 100 ? -3 : 100 - k));
    }
    auto copy = top;
    auto moved = std::move(copy);
    assert(copy.empty() && copy.k() == 0);
    copy = std::move(moved);
    assert(copy.kth().value == -3 && moved.empty());
    for (int i = 0; i < 100; ++i) {
        bool erased = top.erase_one(Key(i));
        assert(erased);
    }
    assert(top.sum_topk().value == -360 && copy.total_sum().value == 4950 - 30000);
    top.set_k(0);
    assert(!top.has_kth() && top.sum_topk().value == 0);
}

inline void check_transition() {
    TopKSum<ll> small(2), large(8);
    small.insert(-1);
    vector<ll> values;
    for (int i = 0; i < 550; ++i) {
        values.push_back(i * 97 % 379);
        large.insert(values.back());
        if (i >= 500) large.set_k(i / 2);
        if (i < 20 || i >= 500) verify_one(values, large);
    }
    for (int k : {550, 549, 550, 0, 550, 1, 550}) {
        large.set_k(k);
        verify_one(values, large);
    }
    swap(small, large);
    verify_one({-1}, large);
    verify_one(values, small);
    small.set_k(1);
    verify_one(values, small);
    small.set_k(270);
    while (!values.empty()) {
        bool erased = small.erase_one(values.back());
        assert(erased);
        values.pop_back();
        if (values.size() % 13 == 0 || values.size() >= 500) verify_one(values, small);
    }
    small.insert(5);
    verify_one({5}, small);
}

#include "top_k_value_self_check.cpp"

int main() {
    check_top_k_value_semantics<TopKSum<ll>>();
    random_check();
    sliding_window_check();
    check_limits<bool, false>();
    check_limits<signed char, true>();
    check_limits<unsigned char, false>();
    check_limits<short, false>();
    check_limits<unsigned short, true>();
    check_limits<int, true>();
    check_limits<unsigned, false>();
    check_limits<ll, false>();
    check_limits<unsigned long long, true>();
    check_key();
    check_transition();
}
