#define STANDALONE
#include <limits>
#include <cassert>
#include <type_traits>
#include <vector>
#include <algorithm>
#include "../datastructure/segmenttree/segbeats.cpp"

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
            seg.assign(l, r, x);
            fill(a.begin() + l, a.begin() + r, x);
    }
}

void self_check() {
    mt19937 rng(36);
    for (int n : {0, 1, 2, 3, 5, 6, 7, 8, 9, 15, 16, 17, 31, 32, 33}) {
        vector<ll> a(n);
        for (auto &x : a) x = int(rng() % 101) - 50;
        SegmentTreeBeats<ll> seg(a);
        assert(seg.seg.size() == 2 * size_t(max(n, 1)));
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

void shared_paths() {
    for (int n = 1; n <= 33; ++n) {
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
            vector<ll> a(n);
            for (int i = 0; i < n; ++i) a[i] = (i & 1) ? i : -i;
            SegmentTreeBeats<ll> seg(a);
            apply_update(seg, a, 2, 0, n, 10);
            apply_update(seg, a, 0, l, r, 11);
            check_all(seg, a);
            apply_update(seg, a, 1, l, r, 9);
            check_all(seg, a);
            check_query(seg, a, l, r);
            apply_update(seg, a, 3, 0, n, 31);
            apply_update(seg, a, 2, l, r, -11);
            check_all(seg, a);
            for (int i = 0; i < n; ++i) assert(seg.get(i) == a[i]);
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

template<class T>
void composed_updates(T large, T delta) {
    using Wide = __int128_t;
    const T hi = numeric_limits<T>::max();
    SegmentTreeBeats<T> alternating({0, hi, -hi, 0, 0, 0, hi, 0});
    assert(alternating.sum(1, 7) == hi);
    for (int sign : {1, -1}) {
        auto check = [&](vector<T> v, T shift, T extra) {
            for (auto& x : v) x *= sign;
            SegmentTreeBeats<T> seg(v);
            vector<Wide> a(v.begin(), v.end());
            int n = v.size();
            auto add = [&](T x) {
                seg.add(0, n, sign * x);
                for (auto& y : a) y += sign * x;
            };
            add(shift);
            if (sign > 0) seg.chmin(0, n, 10);
            else seg.chmax(0, n, -10);
            for (auto& y : a) y = sign * min<Wide>(sign * y, 10);
            add(extra);

            assert(seg.all_sum() == accumulate(a.begin(), a.end(), Wide(0)));
            assert(seg.all_min() == *min_element(a.begin(), a.end()));
            assert(seg.all_max() == *max_element(a.begin(), a.end()));
            for (int i = 0; i < n; ++i) assert(seg.get(i) == a[i]);
            for (int l = 0; l < n; ++l) for (int r = l + 1; r <= n; ++r) {
                auto first = a.begin() + l, last = a.begin() + r;
                assert(seg.sum(l, r) == accumulate(first, last, Wide(0)));
                assert(seg.range_min(l, r) == *min_element(first, last));
                assert(seg.range_max(l, r) == *max_element(first, last));
            }
        };
        check({0, large}, 0, delta);
        check({-hi, 0}, hi, delta);
        check({0, large, -1, 0}, 0, delta);
        check({-hi / 2, -hi / 2 + 1}, 0, hi - 2);
    }
}

template<class T>
void delayed_extremes() {
    using Wide = __int128_t;
    const T hi = numeric_limits<T>::max();
    const T lo = numeric_limits<T>::lowest();
    for (int sign : {1, -1}) {
        vector<T> v = {lo, lo + 1, hi, hi - 1, lo, lo + 1, hi, hi - 1};
        SegmentTreeBeats<T> seg(v);
        vector<Wide> a(v.begin(), v.end());
        int l = sign > 0 ? 0 : 2;
        for (int i = 0; i < 33; ++i) {
            T delta = (i % 2 ? -sign : sign) * hi;
            for (int j = 0; j < 2; ++j) {
                seg.add(l, l + 2, delta);
                for (int k = l; k < l + 2; ++k) a[k] += delta;
            }
        }
        auto copy = seg;
        for (int i = 0; i < 8; ++i) assert(copy.get(i) == a[i]);
        seg.chmin(0, 8, 10);
        seg.chmax(0, 8, -10);
        seg.add(0, 8, sign * (hi / 16));
        for (auto& x : a) x = clamp<Wide>(x, -10, 10) + sign * (hi / 16);
        for (int i = 0; i < 8; ++i) assert(seg.get(i) == a[i]);
        assert(seg.all_sum() == accumulate(a.begin(), a.end(), Wide(0)));
    }
}

void compact_layout() {
    mt19937 rng(712);
    for (int n : {257, 381, 509, 511, 512, 513, 1000, 1025}) {
        vector<ll> a(n);
        for (int i = 0; i < n; ++i) a[i] = (i & 1) ? 10000 : -10000;
        SegmentTreeBeats<ll> seg(a);
        assert(seg.seg.size() == 2 * size_t(n));
        int border = seg.base - n;
        for (int i = 0; i < n; ++i) {
            assert(seg.seg[n + i].len == 1);
            assert(seg.get(i) == a[i]);
        }
        for (int step = 0; step < 2400; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (step % 3 == 0) l = n - border;
            if (step % 7 == 0) r = n;
            if (l > r) swap(l, r);
            int op = step < 800 ? step % 2 : rng() % 4;
            ll x = step < 800 ? (op ? -1 : 1) * (10000 - step) : int(rng() % 201) - 100;
            apply_update(seg, a, op, l, r, x);
            if (step % 19 == 0) {
                check_all(seg, a);
                check_query(seg, a, l, r);
                int i = rng() % n;
                assert(seg.get(i) == a[i]);
                seg.set(i, x);
                a[i] = x;
            }
        }
        for (int i = 0; i < n; ++i) assert(seg.get(i) == a[i]);
    }
}

void wide_integers() {
    using I = __int128_t;
    using U = __uint128_t;
    const I hi = numeric_limits<I>::max(), lo = numeric_limits<I>::lowest();
    SegmentTreeBeats<I> signed_tree({hi, hi, lo, lo});
    assert(signed_tree.all_sum() == -2);
    signed_tree.chmin(0, 2, hi - 1);
    signed_tree.chmax(2, 4, lo + 1);
    assert(signed_tree.all_sum() == -2);
    signed_tree.add(0, 2, -hi);
    signed_tree.add(2, 4, hi);
    assert(signed_tree.sum(0, 4) == -2);
    assert(signed_tree.get(1) == -1 && signed_tree.get(2) == 0);
    signed_tree.assign(0, 4, lo);
    signed_tree.set(1, hi);
    assert(signed_tree.sum(0, 2) == -1);
    const U top = numeric_limits<U>::max();
    SegmentTreeBeats<U> unsigned_tree({top, 0, 0, 0, 0});
    unsigned_tree.chmin(0, 4, top - 10);
    unsigned_tree.chmax(1, 5, 1);
    unsigned_tree.add(0, 5, 1);
    assert(unsigned_tree.all_sum() == top - 1);
    assert(unsigned_tree.get(0) == top - 9);
    assert(unsigned_tree.range_min(0, 5) == 2);
}

int main() {
    compact_layout();
    wide_integers();
    delayed_extremes<int>();
    delayed_extremes<ll>();
    composed_updates<int>(2000000000, 200000000);
    composed_updates<ll>(9000000000000000000LL, 1000000000000000000LL);
    SegmentTreeBeats<ll> empty;
    check_all(empty, {});
    check_query(empty, {}, 0, 0);
    self_check();
    aligned_boundaries();
    shared_paths();
    extreme_values();
}
