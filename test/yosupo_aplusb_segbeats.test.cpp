#define STANDALONE
#include <limits>
#include <vector>
#include <algorithm>
#include "../datastructure/segmenttree/segbeats.cpp"

#include <cassert>
#include <numeric>
#include <random>

using ll = long long;
using namespace std;

void check_query(SegmentTreeBeats<ll>& seg, const vector<ll>& a, int l, int r) {
    auto first = a.begin() + l, last = a.begin() + r;
    assert(seg.sum(l, r) == accumulate(first, last, 0LL));
    auto [mn, mx] = minmax_element(first, last);
    assert(seg.range_min(l, r) == (l == r ? numeric_limits<ll>::max() : *mn));
    assert(seg.range_max(l, r) == (l == r ? numeric_limits<ll>::lowest() : *mx));
}

void check_all(const SegmentTreeBeats<ll>& seg, const vector<ll>& a) {
    assert(seg.all_sum() == accumulate(a.begin(), a.end(), 0LL));
    auto [mn, mx] = minmax_element(a.begin(), a.end());
    assert(seg.all_min() == (a.empty() ? numeric_limits<ll>::max() : *mn));
    assert(seg.all_max() == (a.empty() ? numeric_limits<ll>::lowest() : *mx));
}

void apply_update(SegmentTreeBeats<ll>& seg, vector<ll>& a, int op, int l, int r, ll x) {
    switch (op) {
        case 0:
            seg.chmin(l, r, x);
            for (int i = l; i < r; ++i) a[i] = min(a[i], x);
            break;
        case 1:
            seg.chmax(l, r, x);
            for (int i = l; i < r; ++i) a[i] = max(a[i], x);
            break;
        case 2:
            seg.add(l, r, x);
            for (int i = l; i < r; ++i) a[i] += x;
            break;
        case 3:
            seg.update(l, r, x);
            fill(a.begin() + l, a.begin() + r, x);
    }
}

void self_check() {
    mt19937 rng(36);
    for (int n : {0, 1, 2, 3, 5, 6, 7, 8, 9, 15, 16, 17, 31, 32, 33}) {
        vector<ll> a(n);
        for (auto &x : a) x = int(rng() % 101) - 50;
        SegmentTreeBeats<ll> seg(a);
        for (int i = n; i < seg.n; ++i) {
            const auto &leaf = seg.seg[seg.n + i];
            assert(leaf.sum == 0 && leaf.len == 0 && leaf.mnc == 0 && leaf.mxc == 0);
            assert(leaf.mn == numeric_limits<ll>::max() && leaf.mn2 == leaf.mn);
            assert(leaf.mx == numeric_limits<ll>::lowest() && leaf.mx2 == leaf.mx && leaf.add == 0);
        }
        for (int step = 0; step < 500; ++step) {
            check_all(seg, a);
            check_query(seg, a, 0, n);
            assert(seg.seg[1].len == n);
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) swap(l, r);
            check_query(seg, a, l, r);
            ll value = int(rng() % 101) - 50;
            apply_update(seg, a, rng() % 4, l, r, value);
        }
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r)
            check_query(seg, a, l, r);
    }
}

void aligned_boundaries() {
    mt19937 rng(247);
    for (int n : {0, 1, 2, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        for (int mode = 0; mode < 4; ++mode) {
            vector<ll> a(n);
            for (int i = 0; i < n; ++i) {
                a[i] = mode == 0 ? i : mode == 1 ? -i : mode == 2 ? (i % 2 ? -n : n) : 0;
            }
            SegmentTreeBeats<ll> seg(a);
            for (int step = 0; step < 1000; ++step) {
                int width = 1 << (rng() % 8);
                int l = min(n, int(rng() % (n / width + 1)) * width);
                int r = min(n, l + width);
                if (step % 4 == 0) l = 0, r = n;
                if (step % 7 == 0) r = l;
                ll x = step % 5 == 0 ? n - step : int(rng() % 101) - 50;
                apply_update(seg, a, rng() % 4, l, r, x);
                check_all(seg, a);
                if (n) {
                    int i = rng() % n;
                    assert(seg.get(i) == a[i]);
                    check_query(seg, a, i, i + 1);
                }
                check_query(seg, a, l, r);
                check_query(seg, a, 0, n);
                l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                check_query(seg, a, l, r);
            }
            for (int i = 0; i < n; ++i) {
                assert(seg.get(i) == a[i]);
                check_query(seg, a, i, i + 1);
            }
        }
    }
}

void extreme_values() {
    const ll hi = numeric_limits<ll>::max(), lo = numeric_limits<ll>::lowest();
    vector<ll> a{0, 0, hi};
    SegmentTreeBeats<ll> seg(a);
    for (int op : {0, 1, 3, 3}) {
        apply_update(seg, a, op, 2, 3, a[2] == hi ? lo : hi);
        for (int l = 0; l <= 3; ++l) for (int r = l; r <= 3; ++r)
            check_query(seg, a, l, r);
    }
    for (ll edge : {lo, hi}) {
        ll delta = edge == lo ? 1 : -1;
        a = {edge, 0};
        seg = SegmentTreeBeats<ll>(a);
        apply_update(seg, a, 2, 0, 2, delta);
        assert(seg.seg[1].mn2 == seg.range_max(0, 2));
        assert(seg.seg[1].mx2 == seg.range_min(0, 2));
        check_query(seg, a, 0, 2);
        check_query(seg, a, 0, 1);
    }
}

int main() {
    SegmentTreeBeats<ll> empty;
    check_all(empty, {});
    check_query(empty, {}, 0, 0);
    self_check();
    aligned_boundaries();
    extreme_values();
}
