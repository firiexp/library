#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#include "../math/modular/modint_base.cpp"
#include "../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp"
#include "../datastructure/range_statistics/static_range_distinct_sum.cpp"
#include "../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp"

template<class U, class T, class F>
inline void check(const vector<T> &a, F weight) {
    int calls = 0;
    const StaticRangeDistinctSum<T, U> distinct(a, [&](const T &value) {
        ++calls;
        return weight(value);
    });
    int n = a.size(), built_calls = calls;
    vector<pair<int, int>> queries;
    for (int l = 0; l <= n; ++l)
        for (int r = l; r <= n; ++r) queries.emplace_back(l, r);
    mt19937 rng(n);
    shuffle(queries.begin(), queries.end(), rng);
    for (auto [l, r] : queries) {
        set<T> seen(a.begin() + l, a.begin() + r);
        U expected{};
        for (const T &value : seen) expected += weight(value);
        assert(distinct.sum(l, r) == expected);
    }
    assert(calls == built_calls);
    if (n == 0) assert(calls == 0);
}

struct Key {
    int value, id;
    bool operator<(const Key &other) const { return value < other.value; }
};

struct UncopyableKey {
    int value;
    UncopyableKey() = default;
    UncopyableKey(const UncopyableKey &) = delete;
    UncopyableKey &operator=(const UncopyableKey &) = default;
    bool operator<(const UncopyableKey &x) const { return value < x.value; }
};

inline void check_boundary(int n, int kinds, mt19937 &rng) {
    vector<int> id(n);
    for (int i = 0; i < n; ++i) id[i] = i < kinds ? i : int(rng() % kinds);
    shuffle(id.begin(), id.end(), rng);
    vector<ll> key(n);
    for (int i = 0; i < n; ++i) key[i] = 1000000000000003LL * (id[i] - n / 2);
    auto weight = [](ll x) { return x % 10007; };
    const StaticRangeDistinctSum<ll, ll> distinct(key, weight);
    for (int q = 0; q < 150; ++q) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        if (q == 0) l = 0, r = n;
        if (q == 1) l = r = n;
        vector<bool> seen(kinds);
        ll expected = 0;
        for (int i = l; i < r; ++i) if (!seen[id[i]]) {
            expected += weight(key[i]);
            seen[id[i]] = true;
        }
        assert(distinct.sum(l, r) == expected);
    }
}

int main() {
    auto weight = [](int x) { return 1LL * x * x * x - 4; };
    check<ll>(vector<int>{}, weight);
    check<ll>(vector<string>{"", "abc", "a", "abc", "", "ab"},
              [](const string &s) { return (ll)s.size() - 2; });
    check<ll>(vector<Key>{{1, 0}, {-2, 1}, {1, 2}, {3, 3}, {-2, 4}},
              [](const Key &x) { return x.value; });
    check<ll>(vector<bool>{false, true, true, false}, [](bool b) { return b ? 3 : -10; });
    check<ll>(vector<ll>{LLONG_MIN, 0, LLONG_MAX, LLONG_MIN}, [](ll x) { return x % 13; });
#ifdef __SIZEOF_INT128__
    check<ll>(vector<__int128_t>{-(__int128_t(1) << 100), 0, 1, -(__int128_t(1) << 100)},
              [](__int128_t x) { return ll(x % 7); });
    check<ll>(vector<__uint128_t>{0, ~__uint128_t(0), 1, 1, ~__uint128_t(0)},
              [](__uint128_t x) { return ll(x % 11); });
#endif
    vector<UncopyableKey> keys(64);
    for (int i = 0; i < 64; ++i) keys[i].value = i % 3;
    const StaticRangeDistinctSum<UncopyableKey, ll> locked(keys, [](const auto &x) { return x.value; });
    assert(locked.sum(2, 5) == 3 && locked.sum(31, 33) == 3);
    for (int n : {1, 2, 63, 64, 65, 127, 128, 129}) {
        check<ll>(vector<int>(n, -2), weight);
        vector<int> a(n);
        iota(a.begin(), a.end(), -n / 2);
        check<ll>(a, weight);
        for (int i = 0; i < n; ++i) a[i] = i % 5 - 2;
        check<ll>(a, weight);
        check<modint<7>>(a, weight);
        iota(a.begin(), a.end(), -n / 2);
        if (n > 1) a.back() = a.front();
        check<ll>(a, weight);
        check<modint<7>>(a, weight);
    }
    mt19937 rng(324);
    for (int tc = 0; tc < 600; ++tc) {
        vector<int> a(rng() % 45);
        for (int &x : a) x = int(rng() % 15) - 7;
        check<ll>(a, weight);
    }
    for (int n : {1023, 1024, 1025, 4096, 4097}) {
        for (int k : {1, n / 8, n / 4 - 1, n / 4, n / 4 + 1, n / 2, n - 65, n - 64, n - 63, n - 1, n})
            check_boundary(n, k, rng);
    }
    vector<int> large(4097);
    for (int &x : large) x = rng() % 200;
    const StaticRangeDistinctSum<int, ll> distinct(large, weight);
    for (int q = 0; q < 500; ++q) {
        int l = rng() % (large.size() + 1), r = rng() % (large.size() + 1);
        if (l > r) swap(l, r);
        set<int> seen(large.begin() + l, large.begin() + r);
        ll expected = 0;
        for (int x : seen) expected += weight(x);
        assert(distinct.sum(l, r) == expected);
    }
}
