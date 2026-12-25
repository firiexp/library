#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../datastructure/range_statistics/static_range_mode.cpp"

template<class T>
void check(const vector<T> &a) {
    const StaticRangeMode<T> mode(a);
    for (int l = int(a.size()) - 1; l >= 0; --l) {
        map<T, int> count;
        int expected = 0;
        for (int r = l + 1; r <= int(a.size()); ++r) {
            expected = max(expected, ++count[a[r - 1]]);
            auto [value, freq] = mode.query(l, r);
            assert(freq == expected && count.at(value) == expected);
        }
    }
}

void check_boundaries() {
    vector<int> a(259);
    iota(a.begin(), a.end(), 0);
    a[50] = a[68] = -1;
    a[35] = a[140] = a[205] = -2;
    check(a);
    for (int i : {16, 17, 18, 19, 239, 240, 241, 242}) a[i] = -3;
    check(a);
    mt19937 rng(709);
    for (int k : {16, 17, 31, 63, 64, 65, 66, 97, 191, 255}) {
        for (int n : {255, 256, 257}) {
            vector<int> b(n);
            for (int i = 0; i < n; ++i) b[i] = i < k ? i : int(rng() % (n == 257 ? 3 : k));
            shuffle(b.begin(), b.end(), rng);
            check(b);
        }
    }
    vector<__int128_t> signed_values;
    vector<__uint128_t> unsigned_values;
    for (int i = 0; i < 263; ++i) {
        signed_values.push_back((__int128_t(1) << 86) * (i % 97 - 50));
        unsigned_values.push_back((__uint128_t(1) << 90) * (i % 63));
    }
    check(signed_values);
    check(unsigned_values);
}

void check_representative() {
    struct Key {
        int value, index;
        bool operator<(const Key &other) const { return value < other.value; }
    };
    for (int k : {1, 12, 64, 65, 87, 257}) {
        vector<Key> a;
        for (int i = 0; i < 257; ++i) a.push_back({i % k, i});
        const StaticRangeMode<Key> mode(a);
        for (int l = 0; l < 257; ++l) for (int r = l + 1; r <= 257; ++r) {
            auto [key, freq] = mode.query(l, r);
            assert(l <= key.index && key.index < r);
            assert(freq == (r - l + k - 1) / k);
            assert((key.value - l % k + k) % k + (freq - 1) * k < r - l);
        }
    }
}

int main() {
    check_boundaries();
    check_representative();
    check(vector<int>{});
    check(vector<string>{"red", "blue", "green", "blue", "red", "green", "green"});
    check(vector<long long>{LLONG_MIN, LLONG_MAX, LLONG_MAX, 0, LLONG_MIN});
    for (int n : {1, 15, 16, 17, 63, 64, 65, 255, 256, 257, 319, 320, 321}) {
        vector<int> a(n, -7);
        check(a);
        iota(a.begin(), a.end(), -n);
        check(a);
        for (int i = 0; i < n; ++i) a[i] = i % 3;
        check(a);
    }
    vector<int> a(7);
    for (int mask = 0; mask < 2187; ++mask) {
        int digits = mask;
        for (int &x : a) {
            x = digits % 3;
            digits /= 3;
        }
        check(a);
    }
    mt19937 rng(562);
    for (int kinds : {2, 4, 8, 16, 17}) {
        int n = 16 * kinds * kinds;
        vector<int> b(n);
        for (int &x : b) x = rng() % kinds;
        const StaticRangeMode<int> mode(b);
        for (int trial = 0; trial < 1000; ++trial) {
            int l = rng() % n, r = l + 1 + rng() % (n - l);
            if (trial == 0) l = 0, r = n;
            vector<int> count(kinds);
            for (int i = l; i < r; ++i) ++count[b[i]];
            auto [value, freq] = mode.query(l, r);
            assert(freq == *max_element(count.begin(), count.end()));
            assert(0 <= value && value < kinds && count[value] == freq);
        }
    }
    for (int trial = 0; trial < 250; ++trial) {
        vector<int> values(1 + rng() % 70);
        int kinds = 1 + rng() % values.size();
        for (int &x : values) x = rng() % kinds;
        check(values);
    }
}
