#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/segmenttree/weighted_range_chmax.cpp"

using U = uint32_t;

inline void check(WeightedRangeChmax& seg, U l, U r, U x, U floor, uint64_t expected) {
    uint64_t delta = seg.chmax(l, r, x, floor);
    assert(delta == expected);
}

inline void differential(const vector<U>& weights, int steps, mt19937& rng, int mode) {
    U n = weights.size();
    WeightedRangeChmax tree(weights);
    vector<U> a(n);
    auto apply = [&](U l, U r, U x, U floor) {
        uint64_t expected = 0;
        for (U i = l; i < r; ++i) {
            U old = max(a[i], floor);
            a[i] = max(x, a[i]);
            expected += uint64_t(max(a[i], floor) - old) * weights[i];
        }
        check(tree, l, r, x, floor, expected);
    };
    for (int i = 0; i < steps; ++i) {
        U l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) swap(l, r);
        U x = mode == 0 ? rng() % 16 : mode == 1 ? rng() : UINT32_MAX - steps + i;
        U floor = i % 3 ? rng() % max(x, 1u) : 0;
        if (i % 17 == 6) floor = UINT32_MAX;
        if (i % 11 == 5) r = min(n, l + 1);
        if (i % 19 == 7) l = 0, r = n;
        apply(l, r, x, floor);
    }
    apply(0, n, UINT32_MAX, 0);
    apply(0, n, UINT32_MAX, 0);
}

int main() {
    WeightedRangeChmax empty({});
    check(empty, 0, 0, 4, 0, 0);
    WeightedRangeChmax tree({2, 3, 0, 5});
    check(tree, 1, 3, 7, 0, 21);
    check(tree, 0, 4, 7, 4, 21);
    check(tree, 0, 4, 9, 0, 20);
    check(tree, 0, 2, 11, 13, 0);
    check(tree, 0, 4, 11, 0, 10);
    WeightedRangeChmax large({1, UINT32_MAX - 1});
    check(large, 0, 2, UINT32_MAX, 0, uint64_t(UINT32_MAX) * UINT32_MAX);
    mt19937 rng(2348);
    for (int n = 1; n <= 100; ++n) {
        for (int rep = 0; rep < 20; ++rep) {
            vector<U> weights(n);
            for (U& w : weights) w = rng() % 10000;
            differential(weights, 200, rng, rep % 3);
        }
    }
    for (int n : {15, 16, 17, 255, 256, 257, 4095, 4096, 4097, 65535, 65536, 65537}) {
        vector<U> weights(n, 1);
        weights[n / 2] = UINT32_MAX - n + 1;
        differential(weights, 250, rng, 2);
        WeightedRangeChmax seg(weights);
        check(seg, n / 2, n / 2 + 1, 1, 0, weights[n / 2]);
        check(seg, 0, n, UINT32_MAX, 0, uint64_t(UINT32_MAX) * UINT32_MAX - weights[n / 2]);
        check(seg, 0, n, UINT32_MAX, UINT32_MAX, 0);
    }
}
