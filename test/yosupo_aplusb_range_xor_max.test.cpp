#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/gf2/range_xor_max.cpp"
#include "../math/gf2/xor_basis.cpp"

template<class T>
void check(const vector<T> &a, mt19937_64 &rng) {
    int n = a.size();
    vector<tuple<int, int, T>> queries;
    for (int l = 0; l <= n; ++l) {
        for (int r = l; r <= n; ++r) queries.emplace_back(l, r, rng());
    }
    shuffle(queries.begin(), queries.end(), rng);
    auto result = range_xor_max(a, queries);
    assert(result.size() == queries.size());
    for (int i = 0; i < (int)queries.size(); ++i) {
        auto [l, r, x] = queries[i];
        T best = x;
        for (int mask = 0; mask < (1 << (r - l)); ++mask) {
            T value = x;
            for (int j = l; j < r; ++j) {
                if (mask >> (j - l) & 1) value ^= a[j];
            }
            best = max(best, value);
        }
        assert(result[i] == best);
    }
}

template<class T>
void compare_bases(mt19937_64& rng) {
    constexpr int bits = numeric_limits<T>::digits;
    constexpr int n = 24 * bits + 5;
    vector<T> a(n);
    vector<tuple<int, int, T>> queries;
    for (int mode = 0; mode < 6; ++mode) {
        for (int i = 0; i < n; ++i) {
            T x = rng();
            if (mode == 1) x &= T(0x5555555555555555ULL);
            if (mode == 2 && __builtin_parityll(x)) x ^= 1;
            if (mode == 3) x = T(1) << (i % bits);
            if (mode == 4 && i < n / 2) x = T(-1);
            if (mode == 5) x = 0;
            a[i] = x;
        }
        for (int count : {1, 120, 700}) {
            queries = {{0, 0, T(-1)}, {n, n, 0}, {2, n - 2, T(7)}};
            for (int i = 0; i < count; ++i) {
                int l = 2 + rng() % (n - 3), r = 2 + rng() % (n - 3);
                if (l > r) swap(l, r);
                if (count == 120) r = min(n - 2, l + int(rng() % 11));
                queries.emplace_back(l, r, rng());
            }
            auto actual = range_xor_max(a, queries);
            for (int i = 0; i < int(queries.size()); ++i) {
                auto [l, r, x] = queries[i];
                XorBasis<T> basis;
                for (int j = l; j < r; ++j) basis.add(a[j]);
                assert(actual[i] == basis.get_max(x));
            }
        }
    }
}

int main() {
    mt19937_64 rng(811);
    compare_bases<uint8_t>(rng);
    compare_bases<uint16_t>(rng);
    compare_bases<uint32_t>(rng);
    compare_bases<uint64_t>(rng);
    for (int t = 0; t < 500; ++t) {
        vector<uint32_t> a(12);
        for (auto &x : a) x = rng();
        check(a, rng);
    }
    check<uint8_t>({}, rng);
    check<uint8_t>({0, 3, 3, 2, 1, 0, 255}, rng);
    uint64_t high = uint64_t(1) << 63;
    check<uint64_t>({high, high + 1, 0, high, 1, UINT64_MAX}, rng);
    using u128 = __uint128_t;
    u128 high128 = u128(1) << 127;
    check<u128>({high128, high128 + 1, 0, u128(1) << 64, 1, ~u128(0)}, rng);
    {
        vector<u128> a128(300);
        for (int i = 0; i < 300; ++i) a128[i] = u128(1) << (i % 128);
        vector<tuple<int, int, u128>> q128;
        vector<u128> exp128;
        for (int i = 0; i < 200; ++i) {
            int l = rng() % 301, r = rng() % 301;
            if (l > r) swap(l, r);
            u128 x = (u128(rng()) << 64) | rng();
            q128.emplace_back(l, r, x);
            for (int j = l; j < r; ++j) x |= a128[j];
            exp128.push_back(x);
        }
        assert(range_xor_max(a128, q128) == exp128);
    }
    assert(range_xor_max<unsigned>({1}, {}).empty());

    int n = 200000;
    vector<uint64_t> a(n);
    vector<tuple<int, int, uint64_t>> queries;
    vector<uint64_t> expected;
    for (int i = 0; i < n; ++i) a[i] = uint64_t(1) << (i % 64);
    for (int i = 0; i < n; ++i) {
        int r = rng() % (n + 1);
        int l = max(0, r - int(rng() % 130));
        uint64_t x = rng();
        queries.emplace_back(l, r, x);
        for (int j = l; j < r; ++j) x |= a[j];
        expected.push_back(x);
    }
    assert(range_xor_max(a, queries) == expected);
}
