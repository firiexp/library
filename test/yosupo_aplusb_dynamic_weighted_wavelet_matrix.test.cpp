#define STANDALONE

#include <algorithm>
#include <cassert>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <type_traits>

#include "../datastructure/wavelet_matrix/dynamic_weighted_wavelet_matrix.cpp"
#include <charconv>
#include "../util/basic/fastio.cpp"

struct BruteResult {
    int count;
    ll sum;
};

inline BruteResult brute_less(const vector<int> &a, const vector<ll> &w, int l, int r, int x, bool equal) {
    BruteResult res{0, 0};
    for (int i = l; i < r; ++i) {
        if (a[i] < x || (equal && a[i] == x)) {
            ++res.count;
            res.sum += w[i];
        }
    }
    return res;
}

inline BruteResult brute_equal(const vector<int> &a, const vector<ll> &w, int l, int r, int x) {
    BruteResult res{0, 0};
    for (int i = l; i < r; ++i) {
        if (a[i] == x) {
            ++res.count;
            res.sum += w[i];
        }
    }
    return res;
}

inline BruteResult brute_range(const vector<int> &a, const vector<ll> &w, int l, int r, int lower, int upper) {
    BruteResult res{0, 0};
    for (int i = l; i < r; ++i) {
        if (lower <= a[i] && a[i] < upper) {
            ++res.count;
            res.sum += w[i];
        }
    }
    return res;
}

inline ll brute_sum_k_smallest(const vector<int> &a, const vector<ll> &w, int l, int r, int k) {
    vector<int> ord(r - l);
    for (int i = l; i < r; ++i) ord[i - l] = i;
    sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (a[i] != a[j]) return a[i] < a[j];
        return i < j;
    });
    ll res = 0;
    for (int i = 0; i < k; ++i) res += w[ord[i]];
    return res;
}

inline void check_cursor(const DynamicWeightedWaveletMatrix<int, ll> &wm,
                  const vector<int> &a, const vector<ll> &w, int l, int r) {
    auto root = wm.range_cursor(l, r);
    ll total = 0;
    for (int i = l; i < r; ++i) total += w[i];
    assert(root.count() == r - l && root.sum() == total);
    assert(root.info().count == root.count() && root.info().sum == root.sum());
    assert(root.empty() == (l == r));

    vector<pair<int, BruteResult>> got;
    auto visit = [&](auto &&self, const auto &cur) -> void {
        if (cur.empty()) return;
        if (cur.is_leaf()) {
            got.push_back({cur.value(), {cur.count(), cur.sum()}});
            return;
        }
        auto children = wm.split(cur);
        assert(children.low.count() + children.high.count() == cur.count());
        assert(children.low.sum() + children.high.sum() == cur.sum());
        self(self, children.low);
        self(self, children.high);
    };
    visit(visit, root);

    vector<pair<int, BruteResult>> expected;
    for (int x : wm.vals) {
        BruteResult res = brute_equal(a, w, l, r, x);
        if (res.count != 0) expected.push_back({x, res});
    }
    assert(got.size() == expected.size());
    for (int i = 0; i < (int)got.size(); ++i) {
        assert(got[i].first == expected[i].first);
        assert(got[i].second.count == expected[i].second.count);
        assert(got[i].second.sum == expected[i].second.sum);
    }
}

inline void check_range(const DynamicWeightedWaveletMatrix<int, ll> &wm,
                 const vector<int> &a, const vector<ll> &w, int l, int r, int lower, int upper) {
    auto expected = brute_range(a, w, l, r, lower, upper);
    auto actual = wm.range_count_sum(l, r, lower, upper);
    assert(actual.count == expected.count && actual.sum == expected.sum);
    assert(wm.range_freq(l, r, lower, upper) == expected.count);
    assert(wm.range_sum(l, r, lower, upper) == expected.sum);
}

inline void check_queries(const DynamicWeightedWaveletMatrix<int, ll> &wm,
                   const vector<int> &a, const vector<ll> &w, mt19937 &rng) {
    int n = (int)a.size();
    int l = rng() % (n + 1);
    int r = rng() % (n + 1);
    int x = (int)(rng() % 25) - 12;
    int lower = (int)(rng() % 25) - 12;
    int upper = (int)(rng() % 25) - 12;
    check_range(wm, a, w, l, r, lower, upper);
    if (l > r) swap(l, r);

    BruteResult less = brute_less(a, w, l, r, x, false);
    auto got_less = wm.count_sum_less(l, r, x);
    assert(got_less.count == less.count && got_less.sum == less.sum);
    assert(wm.count_less(l, r, x) == less.count);
    assert(wm.sum_less(l, r, x) == less.sum);

    BruteResult less_equal = brute_less(a, w, l, r, x, true);
    auto got_less_equal = wm.count_sum_less_equal(l, r, x);
    assert(got_less_equal.count == less_equal.count && got_less_equal.sum == less_equal.sum);
    assert(wm.count_less_equal(l, r, x) == less_equal.count);
    assert(wm.sum_less_equal(l, r, x) == less_equal.sum);

    BruteResult equal = brute_equal(a, w, l, r, x);
    auto got_equal = wm.count_sum_equal(l, r, x);
    assert(got_equal.count == equal.count && got_equal.sum == equal.sum);
    assert(wm.freq(l, r, x) == equal.count);
    assert(wm.sum_equal(l, r, x) == equal.sum);

    int k = rng() % (r - l + 1);
    assert(wm.sum_k_smallest(l, r, k) == brute_sum_k_smallest(a, w, l, r, k));
    check_cursor(wm, a, w, l, r);
    vector<int> sorted(a.begin() + l, a.begin() + r);
    sort(sorted.begin(), sorted.end());
    for (int rank = 0; rank < r - l; ++rank) {
        assert(wm.kth_smallest(l, r, rank) == sorted[rank]);
        assert(wm.kth_largest(l, r, rank) == sorted[r - l - 1 - rank]);
    }

    int xi = (int)(rng() % (wm.vals.size() + 3)) - 1;
    BruteResult index_less{0, 0};
    if (xi >= (int)wm.vals.size()) {
        index_less = brute_less(a, w, l, r, 1000000000, false);
    }
    else if (xi > 0) {
        index_less = brute_less(a, w, l, r, wm.vals[xi], false);
    }
    auto got_index = wm.count_sum_less_index(l, r, xi);
    assert(got_index.count == index_less.count && got_index.sum == index_less.sum);
}

inline void self_check_random() {
    mt19937 rng(0);
    for (int tc = 0; tc < 200; ++tc) {
        int n = rng() % 31;
        vector<vector<int>> candidates(n);
        vector<int> a(n);
        vector<ll> w(n);
        DynamicWeightedWaveletMatrix<int, ll> wm(n);

        for (int i = 0; i < n; ++i) {
            int count = rng() % 6 + 1;
            for (int j = 0; j < count; ++j) candidates[i].push_back((int)(rng() % 17) - 8);
            sort(candidates[i].begin(), candidates[i].end());
            candidates[i].erase(unique(candidates[i].begin(), candidates[i].end()), candidates[i].end());
            a[i] = candidates[i][rng() % candidates[i].size()];
            w[i] = (int)(rng() % 41) - 20;
            for (int x : candidates[i]) wm.add_value_candidate(i, x);
            wm.add_value_candidate(i, a[i]);
        }
        wm.build(a, w);

        for (int i = 0; i < n; ++i) {
            assert(wm.get_value(i) == a[i]);
            assert(wm.get_weight(i) == w[i]);
        }
        for (int step = 0; step < 200; ++step) {
            if (n != 0) {
                int k = rng() % n;
                int op = rng() % 6;
                if (op == 0) {
                    int x = candidates[k][rng() % candidates[k].size()];
                    bool changed = wm.set_value(k, x);
                    assert(changed);
                    a[k] = x;
                }
                else if (op == 1) {
                    ll next = (int)(rng() % 81) - 40;
                    wm.set_weight(k, next);
                    w[k] = next;
                }
                else if (op == 2) {
                    ll delta = (int)(rng() % 21) - 10;
                    wm.add_weight(k, delta);
                    w[k] += delta;
                }
                else if (op == 3) {
                    int x = candidates[k][rng() % candidates[k].size()];
                    ll next = (int)(rng() % 81) - 40;
                    bool changed = wm.set(k, x, next);
                    assert(changed);
                    a[k] = x;
                    w[k] = next;
                }
                else if (op == 4) {
                    int old_a = a[k];
                    ll old_w = w[k];
                    bool changed = wm.set_value(k, 1000000 + k);
                    assert(!changed);
                    assert(wm.get_value(k) == old_a && wm.get_weight(k) == old_w);
                }
                else {
                    int old_a = a[k];
                    ll old_w = w[k];
                    bool changed = wm.set(k, 2000000 + k, old_w + 1);
                    assert(!changed);
                    assert(wm.get_value(k) == old_a && wm.get_weight(k) == old_w);
                }
                assert(wm.get_value(k) == a[k]);
                assert(wm.get_weight(k) == w[k]);
            }
            check_queries(wm, a, w, rng);
        }
    }
}

inline void self_check_generic_value() {
    vector<string> values{"bb", "aa", "cc"};
    vector<ll> weights{3, -2, 5};
    DynamicWeightedWaveletMatrix<string, ll> wm(3);
    wm.add_value_candidate(0, "dd");
    wm.add_value_candidate(0, "bb");
    wm.add_value_candidate(1, "ab");
    wm.build(values, weights);

    assert(wm.sum_less(0, 3, string("cc")) == 1);
    bool changed = wm.set_value(0, "dd");
    assert(changed);
    assert(wm.freq(0, 3, string("dd")) == 1);
    changed = wm.set_value(2, "dd");
    assert(!changed);
    assert(wm.get_value(2) == "cc");
    assert(wm.kth_smallest(0, 3, 1) == "cc");
    assert(wm.kth_largest(0, 3, 0) == "dd");

    auto cur = wm.range_cursor(0, 3);
    while (!cur.is_leaf()) {
        auto children = wm.split(cur);
        cur = children.high.empty() ? children.low : children.high;
    }
    assert(cur.value() == "dd");
}

inline void self_check_sum_k_smallest() {
    vector<int> values{2, 1, 1, 3, 1};
    vector<ll> weights{5, 10, 20, -4, 30};
    DynamicWeightedWaveletMatrix<int, ll> wm(5);
    wm.add_value_candidate(0, 1);
    wm.add_value_candidate(3, 1);
    wm.build(values, weights);

    assert(wm.sum_k_smallest(0, 5, 0) == 0);
    assert(wm.sum_k_smallest(0, 5, 1) == 10);
    assert(wm.sum_k_smallest(0, 5, 2) == 30);
    assert(wm.sum_k_smallest(0, 5, 3) == 60);
    assert(wm.sum_k_smallest(0, 5, 4) == 65);
    assert(wm.sum_k_smallest(0, 5, 5) == 61);
    assert(wm.sum_k_smallest(2, 5, 2) == 50);

    bool changed = wm.set_value(0, 1);
    assert(changed);
    assert(wm.sum_k_smallest(0, 5, 1) == 5);
    wm.set_weight(0, -7);
    assert(wm.sum_k_smallest(0, 5, 2) == 3);
    changed = wm.set(3, 1, 40);
    assert(changed);
    assert(wm.sum_k_smallest(0, 5, 4) == 63);
    assert(wm.sum_k_smallest(0, 5, 5) == 93);
}

inline void self_check_fixed_values() {
    vector<int> values{2, -3, 2, 7, 0, -3};
    vector<ll> weights{5, 10, -4, 8, 3, 20};
    DynamicWeightedWaveletMatrix<int, ll> wm(values, weights);
    mt19937 rng(1);

    for (int step = 0; step < 200; ++step) {
        int k = rng() % values.size();
        ll delta = (int)(rng() % 21) - 10;
        wm.add_weight(k, delta);
        weights[k] += delta;
        check_queries(wm, values, weights, rng);
    }
    bool changed = wm.set_value(0, values[0]);
    assert(changed);
    changed = wm.set_value(0, 1000000);
    assert(!changed);
}

inline void self_check_integral_boundaries() {
    DynamicWeightedWaveletMatrix<int, short> small({3, 0, 2, 1}, {16384, 4096, 8192, 4095}, {{0, 0}});
    auto parts = small.split(small.range_cursor(0, 4));
    assert(parts.low.sum() == 8191 && parts.high.sum() == 24576);
    assert(small.range_count_sum(0, 4, 1, 3).sum == 12287);
    bool moved = small.set(0, 0, 1);
    assert(moved);
    auto updated = small.split(small.range_cursor(0, 4));
    assert(updated.low.sum() == 8192 && updated.high.sum() == 8192);
    assert(small.sum_k_smallest(0, 4, 2) == 4097);
    ll low = numeric_limits<ll>::min();
    ll high = numeric_limits<ll>::max();
    vector<ll> values{high, 0, low, -1};
    vector<ll> weights{1, 2, 4, 8};
    DynamicWeightedWaveletMatrix<ll, ll> wm(4);
    wm.add_value_candidate(0, low);
    wm.add_value_candidate(0, high);
    wm.add_value_candidate(2, high);
    wm.build(values, weights);

    assert((wm.vals == vector<ll>{low, -1, 0, high}));
    assert(wm.count_less(0, 4, 0) == 2);
    assert(wm.sum_less_equal(0, 4, 0) == 14);
    bool changed = wm.set_value(0, low);
    assert(changed);
    assert(wm.freq(0, 4, low) == 2);
    changed = wm.set(2, high, -5);
    assert(changed);
    assert(wm.sum_equal(0, 4, high) == -5);
    assert(wm.kth_smallest(0, 4, 0) == low);
    assert(wm.kth_largest(0, 4, 0) == high);
}

inline void self_check_kth_boundaries() {
    for (int n : {1, 2, 65}) {
        vector<int> values(n, -7);
        vector<ll> weights(n, -100);
        for (bool dynamic : {false, true}) {
            DynamicWeightedWaveletMatrix<int, ll> wm(n);
            if (dynamic) {
                for (int i = 0; i < n; ++i) {
                    wm.add_value_candidate(i, -1000);
                    wm.add_value_candidate(i, 1000);
                }
            }
            wm.build(values, weights);
            for (int k = 0; k < n; ++k) {
                assert(wm.kth_smallest(0, n, k) == -7);
                assert(wm.kth_largest(0, n, k) == -7);
                assert(wm.kth_smallest(k, k + 1, 0) == -7);
            }
            if (dynamic) {
                bool changed = wm.set_value(0, 1000);
                assert(changed);
                assert(wm.kth_largest(0, n, 0) == 1000);
                changed = wm.set_value(0, -1000);
                assert(changed);
                assert(wm.kth_smallest(0, n, 0) == -1000);
            }
        }
    }
}

inline void self_check_range_boundaries() {
    const vector<int> candidates{-3, -1, 0, 2, 5, 7, 9, 12};
    for (int n : {0, 1, 2, 7, 8, 9, 31, 32, 33, 63, 64, 65}) {
        for (bool dynamic : {false, true}) {
            vector<int> values(n);
            vector<ll> weights(n);
            DynamicWeightedWaveletMatrix<int, ll> wm(n);
            for (int i = 0; i < n; ++i) {
                values[i] = candidates[i * 5 % candidates.size()];
                weights[i] = i % 11 - 5;
                if (dynamic) for (int x : candidates) wm.add_value_candidate(i, x);
            }
            wm.build(values, weights);
            for (int phase = 0; phase < 2; ++phase) {
                if (phase) {
                    for (int i = 0; i < n; ++i) {
                        weights[i] = i % 17 - 8;
                        wm.set_weight(i, weights[i]);
                        if (dynamic) {
                            values[i] = candidates[i % candidates.size()];
                            bool changed = wm.set_value(i, values[i]);
                            assert(changed);
                        }
                    }
                }
                for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
                    for (int x : {-4, -3, -1, 0, 1, 2, 5, 7, 9, 12, 13}) {
                        auto less = brute_less(values, weights, l, r, x, false);
                        auto actual = wm.count_sum_less(l, r, x);
                        assert(actual.count == less.count && actual.sum == less.sum);
                        assert(wm.count_less(l, r, x) == less.count);
                        assert(wm.sum_less(l, r, x) == less.sum);
                        auto equal = brute_equal(values, weights, l, r, x);
                        actual = wm.count_sum_equal(l, r, x);
                        assert(actual.count == equal.count && actual.sum == equal.sum);
                        assert(wm.freq(l, r, x) == equal.count);
                        assert(wm.sum_equal(l, r, x) == equal.sum);
                    }
                    for (int k : {0, (r - l) / 2, r - l}) {
                        assert(wm.sum_k_smallest(l, r, k) == brute_sum_k_smallest(values, weights, l, r, k));
                    }
                    check_cursor(wm, values, weights, l, r);
                }
            }
        }
    }
}

inline void self_check_empty_ranges() {
    const vector<int> values{1, 5, 10};
    const vector<ll> weights{10, -20, 30};
    DynamicWeightedWaveletMatrix<int, ll> wm(values, weights);
    check_range(wm, values, weights, 0, 3, 10, 5);
    check_range(wm, values, weights, 0, 3, 5, 5);
    check_range(wm, values, weights, 1, 1, 5, 10);
    check_range(wm, values, weights, 3, 0, 5, 10);
    check_range(wm, values, weights, 0, 3, 5, 10);
}

inline void self_check_rebuild() {
    mt19937 rng(49991);
    DynamicWeightedWaveletMatrix<int, ll> wm;
    for (int n : {1, 0, 65, 1023, 1024, 1025, 4097, 127, 2, 0}) {
        for (int sigma : {1, 2, 3, 15, 16, 17, 1031}) {
            vector<int> v(n);
            vector<ll> w(n);
            wm.init(n);
            wm.reserve_candidates(4 * n);
            for (int i = 0; i < n; ++i) {
                v[i] = rng() % sigma;
                w[i] = int(rng() % 51) - 25;
                if (i % 3) {
                    wm.add_value_candidate(i, v[i]);
                    wm.add_value_candidate(i, -v[i]);
                    wm.add_value_candidate(i, -v[i]);
                }
            }
            wm.build(v, w);
            assert(wm.offset.back() == wm.slot_count);
            assert(wm.value_candidates.empty());
            for (int d = 0; d < wm.lg; ++d) {
                int mid = 0;
                for (int rank : wm.slot_value_index) mid += !(rank >> (wm.lg - d - 1) & 1);
                assert(mid == wm.mid[d]);
            }
            for (int step = 0; n && step < 40; ++step) {
                int i = rng() % n;
                int x = i % 3 ? -v[i] : v[i];
                bool changed = wm.set(i, x, w[i] + 1);
                assert(changed);
                v[i] = x;
                ++w[i];
                changed = wm.set_value(i, sigma + 1);
                assert(!changed);
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (r < l) swap(l, r);
                check_range(wm, v, w, l, r, -sigma / 2, sigma / 2 + 1);
                auto expected = brute_equal(v, w, l, r, x);
                auto actual = wm.count_sum_equal(l, r, x);
                assert(expected.count == actual.count && expected.sum == actual.sum);
                if (l < r) {
                    vector<int> part(v.begin() + l, v.begin() + r);
                    int k = rng() % part.size();
                    nth_element(part.begin(), part.begin() + k, part.end());
                    assert(part[k] == wm.kth_smallest(l, r, k));
                }
            }
        }
    }
}

inline void self_check_pages() {
    mt19937 rng(97283);
    for (int n : {63, 64, 65, 255, 256, 257, 511, 512, 513, 2053}) {
        for (bool fixed : {true, false}) {
            vector<int> v(n), other(n);
            vector<ll> w(n);
            DynamicWeightedWaveletMatrix<int, ll> wm(n);
            for (int i = 0; i < n; ++i) {
                v[i] = (i * 143) % n;
                other[i] = i % 7 == 0 ? -1 : -v[i] - 1;
                if (!fixed) wm.add_value_candidate(i, other[i]);
            }
            wm.build(v, w);
            for (int step = 0; step < 300; ++step) {
                int i = rng() % n;
                if (!fixed) {
                    bool ok = wm.set_value(i, other[i]);
                    assert(ok);
                    swap(v[i], other[i]);
                }
                if (step >= 30) {
                    ll d = int(rng() % 41) - 20;
                    if (step & 1) {
                        wm.add_weight(i, d);
                        w[i] += d;
                    } else {
                        wm.set_weight(i, d);
                        w[i] = d;
                    }
                }
                int l = rng() % n, r = rng() % n;
                if (l > r) swap(l, r);
                if (step % 7 == 0) l = 0, r = n - 1;
                ++r;
                int x = v[rng() % n];
                int y = v[rng() % n];
                if (x > y) swap(x, y);
                check_range(wm, v, w, l, r, x, y + 1);
                auto expected = brute_equal(v, w, l, r, x);
                auto c = wm.count_sum_equal(l, r, x);
                assert(c.count == expected.count && c.sum == expected.sum);
                int k = rng() % (r - l + 1);
                assert(wm.sum_k_smallest(l, r, k) == brute_sum_k_smallest(v, w, l, r, k));
                if (step % 80 == 0) {
                    auto copy = wm;
                    copy.add_weight(i, 123);
                    assert(copy.get_weight(i) == w[i] + 123 && wm.get_weight(i) == w[i]);
                    assert(copy.sum_less(0, n, n) == wm.sum_less(0, n, n) + 123);
                    check_cursor(wm, v, w, l, r);
                }
            }
        }
    }
}

inline void self_check_buckets() {
    ll lo = numeric_limits<ll>::lowest(), hi = numeric_limits<ll>::max();
    for (int len : {31, 32, 33, 127, 128, 129}) {
        int n = 2 * len;
        vector<ll> v(n), w(n);
        for (int i = 0; i < len; ++i) {
            v[2 * i] = lo + 2 * i;
            v[2 * i + 1] = hi - 2 * i;
            w[2 * i] = -i - 1;
            w[2 * i + 1] = i * i;
        }
        DynamicWeightedWaveletMatrix<ll, ll> wm(v, w, {{0, hi}});
        for (int step = 0; step < 2; ++step) {
            for (int i = 0; i <= 2 * len; ++i) {
                ll a = lo + i, b = hi - i;
                int count = 0, leq = 0;
                ll sum = 0;
                for (int j = 0; j < n; ++j) {
                    leq += v[j] <= b;
                    if (a <= v[j] && v[j] < b) {
                        ++count;
                        sum += w[j];
                    }
                }
                auto res = wm.range_count_sum(0, n, a, b);
                assert(res.count == count && res.sum == sum);
                assert(wm.count_less_equal(0, n, b) == leq);
            }
            auto ordered = v;
            sort(ordered.begin(), ordered.end());
            for (int i = 0; i < n; ++i) {
                assert(wm.kth_smallest(0, n, i) == ordered[i]);
                assert(wm.kth_largest(0, n, i) == ordered[n - 1 - i]);
            }
            bool ok = wm.set_value(0, hi);
            assert(ok);
            v[0] = hi;
        }
    }
}

inline void self_check_minimum() {
    ll low = numeric_limits<ll>::min(), high = numeric_limits<ll>::max();
    for (int n : {1, 256}) {
        vector<int> v(n);
        vector<ll> w(n);
        for (int i = 0; i < n; ++i) v[i] = i;
        DynamicWeightedWaveletMatrix<int, ll> wm(v, w, {{0, -1}});
        wm.set_weight(0, low);
        bool ok = wm.set_value(0, -1);
        assert(ok && wm.sum_equal(0, n, -1) == low);
        wm.set_weight(0, high);
        assert(wm.sum_less(0, n, 0) == high);
        ok = wm.set(0, 0, low);
        assert(ok && wm.sum_k_smallest(0, n, 1) == low);
        assert(wm.range_cursor(0, n).sum() == low);
    }
}

inline void self_check_custom() {
    struct Weight {
        int x = 0;
        Weight operator+(const Weight &b) const { return {x + b.x}; }
        Weight operator-(const Weight &b) const { return {x - b.x}; }
        Weight &operator+=(const Weight &b) { x += b.x; return *this; }
    };
    DynamicWeightedWaveletMatrix<bool, Weight> wm({true, false}, {{4}, {-7}}, {{0, false}});
    assert(wm.get_value(0) && !wm.get_value(1));
    bool ok = wm.set_value(0, false);
    assert(ok && wm.sum_equal(0, 2, false).x == -3);
    auto children = wm.split(wm.range_cursor(0, 2));
    assert(!children.low.value() && children.high.empty());
    assert(wm.sum_k_smallest(0, 2, 1).x == 4);
#if defined(__SIZEOF_INT128__)
    __int128_t x = __int128_t(1) << 90;
    DynamicWeightedWaveletMatrix<__int128_t, __int128_t> wide({x, 2 * x}, {x, -x}, {{0, 3 * x}});
    ok = wide.set(0, 3 * x, 4 * x);
    assert(ok && wide.sum_less(0, 2, 3 * x) == -x);
    assert(wide.kth_largest(0, 2, 0) == 3 * x);
#endif
}

int main() {
    self_check_custom();
    self_check_minimum();
    self_check_buckets();
    self_check_pages();
    self_check_rebuild();
    self_check_empty_ranges();
    self_check_range_boundaries();
    self_check_random();
    self_check_generic_value();
    self_check_sum_k_smallest();
    self_check_fixed_values();
    self_check_integral_boundaries();
    self_check_kth_boundaries();

}
