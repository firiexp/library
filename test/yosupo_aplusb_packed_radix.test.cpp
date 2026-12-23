#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/internal/packed_radix.cpp"

int main() {
    mt19937 rng(512);
    vector<uint64_t> buf;
    for (int n : {0, 1, 2, 257, 2047, 2048, 2049, 65537}) {
        for (uint32_t mask : {0u, 1u, 2047u, 2048u, 0xffc00000u, 0xffffffffu}) {
            vector<uint64_t> keys;
            for (int i = 0; i < n; ++i) keys.push_back((uint64_t(rng() & mask) << 32) | rng());
            auto expected = keys;
            stable_sort(expected.begin(), expected.end(), [](uint64_t a, uint64_t b) {
                return (a >> 32) < (b >> 32);
            });
            packed_radix_detail::sort_by_high_word(keys, buf);
            assert(keys == expected);
            packed_radix_detail::sort_by_high_word(keys, buf);
            assert(keys == expected);
        }
    }
    vector<uint64_t> high_sorted;
    for (uint32_t hi = 0; hi < 32; ++hi) {
        for (uint32_t lo = 64; lo > 0; --lo) high_sorted.push_back((uint64_t(hi) << 32) | lo);
    }
    auto keep = high_sorted;
    packed_radix_detail::sort_by_high_word(high_sorted, buf);
    assert(high_sorted == keep);
}
