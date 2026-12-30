#define STANDALONE

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp"

using ll = long long;

struct BruteResult {
    int count;
    ll sum;
};

inline BruteResult brute_less(const vector<ll> &values, const vector<ll> &weights,
                       int l, int r, ll x, bool equal) {
    BruteResult res{0, 0};
    for (int i = l; i < r; ++i) {
        if (values[i] < x || (equal && values[i] == x)) {
            ++res.count;
            res.sum += weights[i];
        }
    }
    return res;
}

template<class T, class U>
inline void check_kth(const WeightedWaveletMatrix<T, U> &wm,
               const vector<T> &values, const vector<U> &weights,
               int l, int r, const vector<int> &orders) {
    vector<int> order;
    for (int i = l; i < r; ++i) order.push_back(i);
    stable_sort(order.begin(), order.end(), [&](int a, int b) { return values[a] < values[b]; });
    for (int k : orders) {
        auto got = wm.kth_smallest_with_sum(l, r, k);
        U sum{};
        for (int i = 0; i <= k; ++i) sum += weights[order[i]];
        assert(got.value == values[order[k]]);
        assert(got.sum == sum);
        assert(wm.kth_smallest(l, r, k) == values[order[k]]);
        assert(wm.kth_largest(l, r, k) == values[order[r - l - 1 - k]]);
        assert(wm.sum_k_smallest(l, r, k + 1) == sum);
    }
}

template <class T>
inline void check_cursor_tree(const WeightedWaveletMatrix<T, ll> &wm,
                       typename WeightedWaveletMatrix<T, ll>::Cursor cur,
                       const vector<pair<T, ll>> &items) {
    ll sum = 0;
    for (const auto &item : items) sum += item.second;
    assert(cur.count() == (int)items.size());
    assert(cur.sum() == sum);
    assert(cur.info().count == cur.count() && cur.info().sum == sum);
    assert(cur.empty() == items.empty());
    if (cur.is_leaf()) {
        for (const auto &item : items) assert(item.first == cur.value());
        return;
    }
    auto children = wm.split(cur);
    auto again = wm.split(cur);
    assert(again.low.count() == children.low.count());
    assert(again.high.sum() == children.high.sum());
    int split = children.low.count();
    check_cursor_tree(wm, children.low, vector<pair<T, ll>>(items.begin(), items.begin() + split));
    check_cursor_tree(wm, children.high, vector<pair<T, ll>>(items.begin() + split, items.end()));
    assert(cur.count() == (int)items.size() && cur.sum() == sum);
}

inline void check_two_ranges(const WeightedWaveletMatrix<ll, ll> &wm,
                      const vector<ll> &values, const vector<ll> &weights,
                      int l1, int r1, int l2, int r2, int k) {
    vector<ll> sorted;
    for (auto [l, r] : {pair{l1, r1}, pair{l2, r2}}) {
        for (int i = l; i < r; ++i) sorted.push_back(values[i]);
    }
    sort(sorted.begin(), sorted.end());
    if (sorted.empty()) return;
    ll expected = sorted[k];
    ll expected_sum = brute_less(values, weights, l1, r1, expected, false).sum
                    + brute_less(values, weights, l2, r2, expected, false).sum;
    auto a = wm.range_cursor(l1, r1), b = wm.range_cursor(l2, r2);
    ll sum = 0;
    while (!a.is_leaf()) {
        auto x = wm.split(a), y = wm.split(b);
        int low = x.low.count() + y.low.count();
        if (k < low) {
            a = x.low;
            b = y.low;
        } else {
            k -= low;
            sum += x.low.sum() + y.low.sum();
            a = x.high;
            b = y.high;
        }
    }
    assert((a.empty() ? b.value() : a.value()) == expected);
    assert(sum == expected_sum);
}

inline void check_random() {
    mt19937_64 rng(0);
    for (int tc = 0; tc < 1000; ++tc) {
        const int sizes[] = {0, 1, 2, 3, 63, 64, 65, 127, 128, 129};
        int n = tc < 10 ? sizes[tc] : rng() % 258;
        vector<ll> values(n), weights(n);
        for (int i = 0; i < n; ++i) {
            if (tc % 11 == 0) values[i] = -7;
            else if (tc % 3 == 0) values[i] = (int)(rng() % 21) - 10;
            else values[i] = (ll)rng();
            weights[i] = (int)(rng() % 101) - 50;
        }
        if (n && tc % 7 == 0 && tc % 11 != 0) {
            values[0] = numeric_limits<ll>::min();
            values[n - 1] = numeric_limits<ll>::max();
        }

        WeightedWaveletMatrix<ll, ll> wm(values, weights);
        vector<ll> sorted_values = values;
        sort(sorted_values.begin(), sorted_values.end());
        sorted_values.erase(unique(sorted_values.begin(), sorted_values.end()), sorted_values.end());
        assert(wm.vals == sorted_values);

        vector<int> index(n);
        for (int i = 0; i < n; ++i) {
            index[i] = lower_bound(sorted_values.begin(), sorted_values.end(), values[i]) - sorted_values.begin();
        }
        WeightedWaveletMatrix<ll, ll> wm_index;
        wm_index.build_from_index(index, sorted_values, weights);
        size_t sum_size = 0;
        for (int d = 0; d < (int)wm.mid.size(); ++d) {
            int zeros = 0;
            for (int x : index) zeros += !(x >> (wm.lg - d - 1) & 1);
            assert(wm.mid[d] == zeros);
            sum_size += (d + 1 == wm.lg ? n : zeros) + 1;
        }
        assert(wm.zero_sum.size() == sum_size);
        assert(wm_index.zero_sum.size() == sum_size);

        vector<pair<ll, ll>> items;
        for (int i = 0; i < n; ++i) items.emplace_back(values[i], weights[i]);
        sort(items.begin(), items.end());
        check_cursor_tree(wm, wm.range_cursor(0, n), items);
        check_cursor_tree(wm_index, wm_index.range_cursor(n, n), {});

        for (int step = 0; step < 200; ++step) {
            int l = rng() % (n + 1);
            int r = rng() % (n + 1);
            if (l > r) swap(l, r);
            ll x = step % 17 == 0 ? numeric_limits<ll>::min()
                                  : step % 19 == 0 ? numeric_limits<ll>::max()
                                                    : (ll)rng();

            BruteResult less = brute_less(values, weights, l, r, x, false);
            auto got_less = wm.count_sum_less(l, r, x);
            assert(got_less.count == less.count && got_less.sum == less.sum);
            assert(wm.count_less(l, r, x) == less.count);
            assert(wm.sum_less(l, r, x) == less.sum);

            BruteResult less_equal = brute_less(values, weights, l, r, x, true);
            auto got_less_equal = wm.count_sum_less_equal(l, r, x);
            assert(got_less_equal.count == less_equal.count && got_less_equal.sum == less_equal.sum);
            assert(wm.count_less_equal(l, r, x) == less_equal.count);
            assert(wm.sum_less_equal(l, r, x) == less_equal.sum);
            auto equal = wm.count_sum_equal(l, r, x);
            assert(equal.count == less_equal.count - less.count && equal.sum == less_equal.sum - less.sum);
            if (l < r) {
                ll key = values[l + rng() % (r - l)];
                auto same = brute_less(values, weights, l, r, key, true);
                auto low = brute_less(values, weights, l, r, key, false);
                assert(wm.freq(l, r, key) == same.count - low.count);
                assert(wm.sum_equal(l, r, key) == same.sum - low.sum);
            }

            int xi = (int)(rng() % (sorted_values.size() + 5)) - 2;
            BruteResult index_less{0, 0};
            for (int i = l; i < r; ++i) {
                if (index[i] < xi) {
                    ++index_less.count;
                    index_less.sum += weights[i];
                }
            }
            auto got_index = wm_index.count_sum_less_index(l, r, xi);
            assert(got_index.count == index_less.count && got_index.sum == index_less.sum);
            assert(wm_index.count_less_index(l, r, xi) == index_less.count);
            if (l < r) {
                vector<int> orders{0, r - l - 1, int(rng() % (r - l))};
                check_kth(wm, values, weights, l, r, orders);
                check_kth(wm_index, values, weights, l, r, orders);
            }
            if (step < 20) {
                int l2 = rng() % (n + 1), r2 = rng() % (n + 1);
                if (l2 > r2) swap(l2, r2);
                int count = r - l + r2 - l2;
                int k = count ? rng() % count : 0;
                check_two_ranges(wm, values, weights, l, r, l2, r2, k);
                check_two_ranges(wm_index, values, weights, l, r, l2, r2, k);
            }
        }
        wm.build({}, {});
        assert(wm.zero_sum.empty());
        assert(wm.count_sum_less(0, 0, 0).sum == 0);
        wm.build(values, weights);
        assert(wm.zero_sum.size() == sum_size);
        assert(wm.count_sum_less_index(0, n, sorted_values.size()).sum == wm_index.base_sum[n]);
        if (n) check_kth(wm, values, weights, 0, n, {0, n / 2, n - 1});
        wm_index.build_from_index({}, {}, {});
        assert(wm_index.count_sum_less(0, 0, 0).sum == 0);
        wm_index.build_from_index(index, sorted_values, weights);
        if (n) check_kth(wm_index, values, weights, 0, n, {0, n / 2, n - 1});
    }
}

inline void check_bool() {
    vector<bool> v{true, false, false, true};
    vector<ll> w{1, -2, 3, 4};
    const WeightedWaveletMatrix<bool, ll> wm(v, w);
    auto children = wm.split(wm.range_cursor(0, 4));
    static_assert(is_same_v<decltype(children.low.value()), bool>);
    assert(!children.low.value() && children.high.value());
    assert(children.low.sum() == 1 && children.high.sum() == 5);
    assert(wm.sum_less_equal(0, 4, false) == 1);
    assert(wm.sum_equal(1, 4, true) == 4);
    check_kth(wm, v, w, 0, 4, {0, 1, 2, 3});
}

inline void check_generic_value() {
    vector<string> values{"bb", "aa", "cc", "aa"};
    vector<ll> weights{3, -2, 5, 7};
    WeightedWaveletMatrix<string, ll> wm(values, weights);
    assert(wm.count_less(0, 4, string("bb")) == 2);
    assert(wm.sum_less_equal(1, 4, string("bb")) == 5);
    check_cursor_tree(wm, wm.range_cursor(1, 4), {{"aa", -2}, {"aa", 7}, {"cc", 5}});
    check_kth(wm, values, weights, 0, 4, {0, 1, 2, 3});
}

inline void check_value_ranges() {
    vector<int> bounds{numeric_limits<int>::min(), -2, -1, 0, 1, 2, numeric_limits<int>::max()};
    vector<int> values{2, bounds.front(), 2, 0, bounds.back(), -2, 2};
    vector<ll> weights{8, -14, 0, 3, 1LL << 40, 5, -9};
    const WeightedWaveletMatrix<int, ll> wm(values, weights);
    for (int l = 0; l <= (int)values.size(); ++l) for (int r = l; r <= (int)values.size(); ++r) {
        assert(wm.sum_k_smallest(l, r, 0) == 0);
        for (int lower : bounds) {
            int matches = 0;
            ll sum = 0;
            for (int i = l; i < r; ++i) if (values[i] == lower) {
                ++matches;
                sum += weights[i];
            }
            auto same = wm.count_sum_equal(l, r, lower);
            assert(same.count == matches && wm.freq(l, r, lower) == matches);
            assert(same.sum == sum && wm.sum_equal(l, r, lower) == sum);
            for (int upper : bounds) {
                int count = 0;
                ll total = 0;
                for (int i = l; i < r; ++i) if (lower <= values[i] && values[i] < upper) {
                    ++count;
                    total += weights[i];
                }
                auto range = wm.range_count_sum(l, r, lower, upper);
                assert(range.count == count && wm.range_freq(l, r, lower, upper) == count);
                assert(range.sum == total && wm.range_sum(l, r, lower, upper) == total);
            }
        }
    }
}

inline void check_integral_widths() {
    vector<signed char> values{-128, 127, 0, -1, 0};
    vector<int> weights{1, 2, 4, 8, 16};
    WeightedWaveletMatrix<signed char, int> wm(values, weights);
    assert(wm.count_less(0, 5, (signed char)1) == 4);
    assert(wm.sum_less_equal(0, 5, (signed char)0) == 29);
    check_kth(wm, values, weights, 0, 5, {0, 1, 2, 3, 4});
    WeightedWaveletMatrix<int, unsigned char> small({3, 0, 2, 1}, {128, 64, 31, 32});
    auto cur = small.range_cursor(0, 4);
    auto parts = small.split(cur);
    assert(cur.sum() == 255 && parts.low.sum() == 96 && parts.high.sum() == 159);
    assert(small.split(parts.low).high.sum() == 32);
    assert(small.count_sum_less(0, 4, 4).sum == 255);
    assert(small.range_count_sum(0, 4, 1, 3).sum == 63);
    assert(small.kth_smallest_with_sum(0, 4, 2).sum == 127);
    assert(small.weighted_kth(0, 4, 254) == 3);
}

inline void check_kth_all_ranges() {
#ifdef __SIZEOF_INT128__
    for (const vector<int> &values : {vector<int>{-2, 3, 3, -2, 0, 3}, vector<int>(5, -7)}) {
        vector<__int128_t> weights{3, -5, 0, 7, -11, 19};
        weights.resize(values.size());
        weights[0] = __int128_t(1) << 80;
        WeightedWaveletMatrix<int, __int128_t> wm(values, weights);
        for (int l = 0; l < (int)values.size(); ++l) {
            for (int r = l + 1; r <= (int)values.size(); ++r) {
                vector<int> orders;
                for (int k = 0; k < r - l; ++k) orders.push_back(k);
                check_kth(wm, values, weights, l, r, orders);
            }
        }
    }
#endif
    WeightedWaveletMatrix<int, ll> wm({3, 1, 3, 2}, {10, -2, 7, 5});
    auto selected = wm.kth_smallest_with_sum(0, 4, 2);
    assert(selected.value == 3 && selected.sum == 13);
    assert(wm.sum_k_smallest(0, 4, 4) == 20);
    assert(wm.sum_k_smallest(1, 4, 3) == 10);
    for (int n = 1; n <= 7; ++n) {
        vector<ll> weights(n);
        for (int i = 0; i < n; ++i) weights[i] = (1LL << i) * (i % 2 ? -1 : 1);
        for (int mask = 0; mask < (1 << n); ++mask) {
            vector<int> values(n);
            for (int i = 0; i < n; ++i) values[i] = (mask >> i) & 1;
            WeightedWaveletMatrix<int, ll> small(values, weights);
            for (int l = 0; l < n; ++l) {
                for (int r = l + 1; r <= n; ++r) {
                    vector<int> orders;
                    for (int k = 0; k < r - l; ++k) orders.push_back(k);
                    check_kth(small, values, weights, l, r, orders);
                }
            }
        }
    }
}

inline void check_weighted_kth() {
    const ll big = 1LL << 40;
    WeightedWaveletMatrix<int, ll> wm({0, 1, 3, 9}, {-1, big, 0, big});
    assert(wm.weighted_kth(1, 4, big - 1) == 1);
    assert(wm.weighted_kth(1, 4, big) == 9);
    assert(wm.weighted_kth(1, 4, 2 * big - 1) == 9);

    mt19937 rng(792);
    for (int t = 0; t < 300; ++t) {
        int n = 1 + rng() % 15;
        vector<int> values(n);
        vector<ll> weights(n);
        for (int i = 0; i < n; ++i) {
            values[i] = int(rng() % 5) - 2;
            weights[i] = rng() % 4;
        }
        WeightedWaveletMatrix<int, ll> tree(values, weights);
        for (int l = 0; l < n; ++l) {
            vector<int> sorted;
            for (int r = l + 1; r <= n; ++r) {
                sorted.insert(sorted.end(), weights[r - 1], values[r - 1]);
                sort(sorted.begin(), sorted.end());
                for (int k = 0; k < (int)sorted.size(); ++k) {
                    assert(tree.weighted_kth(l, r, k) == sorted[k]);
                }
            }
        }
    }
}

inline void check_sparse_indices() {
    vector<ll> vals(32769);
    for (int i = 0; i < (int)vals.size(); ++i) vals[i] = 5LL * i - 100;
    vals.front() = numeric_limits<ll>::min();
    vals.back() = numeric_limits<ll>::max();
    WeightedWaveletMatrix<ll, ll> wm;
    for (int n : {23, 24, 25, 64, 128, 1025, 0, 17}) {
        vector<int> idx;
        vector<ll> v, w;
        for (int i = 0; i < n; ++i) {
            idx.push_back(i < 25 ? i % 4 : i % 3 ? i * 31 % 32768 : 32768);
            v.push_back(vals[idx.back()]);
            w.push_back(1 + i % 19);
        }
        wm.build_from_index(idx, vals, w);
        for (int x : {0, 1, 2, 3, 4, 8, 8192, 32767, 32768}) {
            auto a = wm.count_sum_less(0, n, vals[x]);
            auto b = brute_less(v, w, 0, n, vals[x], false);
            assert(a.count == b.count && a.sum == b.sum);
            auto c = brute_less(v, w, 0, n, vals[x], true);
            assert(wm.freq(0, n, vals[x]) == c.count - b.count);
            assert(wm.sum_equal(0, n, vals[x]) == c.sum - b.sum);
        }
        if (n) {
            check_kth(wm, v, w, 0, n, {0, 2, n / 2, n - 1});
            assert(wm.weighted_kth(0, n, 0) == vals[0]);
        }
    }
}

inline void check_buckets() {
    for (int len : {1, 2, 31, 32, 33, 64}) {
        ll lo = numeric_limits<ll>::lowest(), hi = numeric_limits<ll>::max();
        vector<ll> v, w;
        for (int i = 0; i < len; ++i) {
            v.push_back(lo + 2 * i);
            v.push_back(hi - 2 * i);
            w.push_back(-i - 1);
            w.push_back(i * i);
        }
        WeightedWaveletMatrix<ll, ll> wm(v, w);
        int n = v.size();
        auto check = [&](ll x) {
            for (int l : {0, 1, n}) {
                auto a = brute_less(v, w, l, n, x, false);
                auto b = brute_less(v, w, l, n, x, true);
                auto less = wm.count_sum_less(l, n, x);
                auto leq = wm.count_sum_less_equal(l, n, x);
                auto eq = wm.count_sum_equal(l, n, x);
                assert(less.count == a.count && less.sum == a.sum);
                assert(leq.count == b.count && leq.sum == b.sum);
                assert(eq.count == b.count - a.count && eq.sum == b.sum - a.sum);
            }
        };
        for (int i = 0; i <= 2 * len; ++i) {
            check(lo + i);
            check(hi - i);
        }
        check(0);
    }
}

inline void check_blocks() {
    mt19937 rng(2912);
    WeightedWaveletMatrix<ll, ll> wm;
    for (int n : {4095, 4096, 4097, 8192, 576, 64}) {
        for (int kinds : {3, 5, 16, 17, 127, 513, n}) {
            vector<ll> v(n), w(n);
            for (int i = 0; i < n; ++i) {
                v[i] = i % kinds - kinds / 2;
                w[i] = (ll(rng() % 21) - 10) * (1LL << 35);
            }
            shuffle(v.begin(), v.end(), rng);
            wm.build(v, w);
            for (int t = 0; t < 50; ++t) {
                int l = t % 4 == 0 ? 0 : t % 4 == 1 ? 63 : rng() % n;
                int r = t % 3 == 0 ? n : min(n, l + 1 + int(rng() % 257));
                ll x = v[rng() % n];
                auto a = brute_less(v, w, l, r, x, false);
                auto b = brute_less(v, w, l, r, x, true);
                auto lo = wm.count_sum_less(l, r, x);
                auto hi = wm.count_sum_less_equal(l, r, x);
                auto same = wm.count_sum_equal(l, r, x);
                assert(lo.count == a.count && lo.sum == a.sum);
                assert(hi.count == b.count && hi.sum == b.sum);
                assert(same.count == b.count - a.count && same.sum == b.sum - a.sum);
                check_kth(wm, v, w, l, r, {0, (r - l) / 2, r - l - 1});
                check_two_ranges(wm, v, w, l, r, n - r, n - l, rng() % (2 * (r - l)));
            }
        }
    }
}

inline void check_rebuild() {
    WeightedWaveletMatrix<ll, ll> wm;
    mt19937 rng(1026);
    for (int n : {4097, 15, 25, 0, 1, 9, 24, 97, 385, 1025, 4096, 8193, 7}) {
        vector<ll> v(n);
        for (int i = 0; i < n; ++i) v[i] = 3LL * i - n;
        shuffle(v.begin(), v.end(), rng);
        wm.build(v, v);
        for (int l : {0, n / 3, n}) {
            ll sum = 0;
            for (int r = l; r <= n; ++r) {
                assert(wm.range_cursor(l, r).sum() == sum);
                assert(wm.sum_k_smallest(l, r, r - l) == sum);
                if (r < n) sum += v[r];
            }
            for (ll x : {-n, 0, n, 2 * n}) {
                auto expected = brute_less(v, v, l, n, x, true);
                auto actual = wm.count_sum_less_equal(l, n, x);
                assert(actual.count == expected.count && actual.sum == expected.sum);
            }
            if (l < n) check_kth(wm, v, v, l, n, {0, (n - l) / 2, n - l - 1});
        }
    }
}

int main() {
    check_rebuild();
    check_buckets();
    check_blocks();
    check_sparse_indices();
    check_weighted_kth();
    WeightedWaveletMatrix<ll, ll> empty;
    static_assert(is_same_v<decltype(empty.range_cursor(0, 0).value()), const ll &>);
    check_cursor_tree(empty, empty.range_cursor(0, 0), {});
    assert(empty.sum_k_smallest(0, 0, 0) == 0);
    assert(empty.count_sum_equal(0, 0, 0).count == 0);
    assert(empty.range_sum(0, 0, -1, 1) == 0);
    check_random();
    check_value_ranges();
    check_generic_value();
    check_bool();
    check_integral_widths();
    check_kth_all_ranges();

}
