#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/segmenttree/weighted_range_chmax.cpp"

int main() {
    using U = uint32_t;
    WeightedRangeChmax empty({});
    assert(empty.chmax(0, 0, 4) == 0);
    WeightedRangeChmax tree({2, 3, 0, 5});
    assert(tree.chmax(1, 3, 7) == 21);
    assert(tree.chmax(0, 4, 7, 4) == 21);
    assert(tree.chmax(0, 4, 9) == 20);
    assert(tree.chmax(0, 2, 11, 13) == 0);
    assert(tree.chmax(0, 4, 11) == 10);
    WeightedRangeChmax large({1, UINT32_MAX - 1});
    assert(large.chmax(0, 2, UINT32_MAX) == uint64_t(UINT32_MAX) * UINT32_MAX);
    mt19937 rng(2348);
    for (int n = 1; n <= 100; ++n) {
        for (int rep = 0; rep < 20; ++rep) {
            vector<U> weights(n), a(n);
            for (U& w : weights) w = rng() % 10000;
            WeightedRangeChmax seg(weights);
            for (int i = 0; i < 200; ++i) {
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                U x = rep & 1 ? rng() : rng() % 16;
                U floor = i % 3 ? rng() % max(x, 1u) : 0;
                uint64_t expected = 0;
                for (int j = l; j < r; ++j) {
                    U before = max(a[j], floor);
                    a[j] = max(a[j], x);
                    expected += uint64_t(max(a[j], floor) - before) * weights[j];
                }
                assert(seg.chmax(l, r, x, floor) == expected);
            }
        }
    }
}
