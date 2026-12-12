#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../math/gf2/range_xor_max.cpp"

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

int main() {
    mt19937_64 rng(811);
    for (int t = 0; t < 500; ++t) {
        vector<uint32_t> a(12);
        for (auto &x : a) x = rng();
        check(a, rng);
    }
    check<uint8_t>({}, rng);
    check<uint8_t>({0, 3, 3, 2, 1, 0, 255}, rng);
    uint64_t high = uint64_t(1) << 63;
    check<uint64_t>({high, high + 1, 0, high, 1, UINT64_MAX}, rng);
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
