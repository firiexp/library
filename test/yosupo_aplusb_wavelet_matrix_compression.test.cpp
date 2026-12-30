#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/wavelet_matrix/wavelet_matrix.cpp"
#include "../datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp"

template<class T>
inline void check_compression() {
    mt19937_64 rng(256);
    WaveletMatrix<T> wm;
    WeightedWaveletMatrix<T, long long> weighted;
    for (int n : {0, 1, 2, 16, 63, 64, 65, 1023, 1024, 1025, 2048, 4096, 0}) {
        for (int mode = 0; mode < 5; ++mode) {
            vector<T> v(n);
            vector<long long> w(n);
            for (int i = 0; i < n; ++i) {
                if (mode == 0) v[i] = T(rng());
                if (mode == 1) v[i] = numeric_limits<T>::lowest();
                if (mode == 2) v[i] = T(rng() % 16);
                if (mode == 3) v[i] = T(n - i);
                if (mode == 4) v[i] = i + 1 == n ? numeric_limits<T>::max() : T(0);
                w[i] = int(rng() % 1001) - 500;
            }
            if (n >= 2 && mode == 0) {
                v[0] = numeric_limits<T>::lowest();
                v[1] = numeric_limits<T>::max();
            }
            auto original = v;
            auto original_weights = w;
            vector<T> vals = v;
            sort(vals.begin(), vals.end());
            vals.erase(unique(vals.begin(), vals.end()), vals.end());
            vector<int> index(n);
            for (int i = 0; i < n; ++i) index[i] = lower_bound(vals.begin(), vals.end(), v[i]) - vals.begin();
            wm.build(v);
            weighted.build(v, w);
            WaveletMatrix<T> reference;
            WeightedWaveletMatrix<T, long long> weighted_reference;
            reference.build_from_index(index, vals);
            weighted_reference.build_from_index(index, vals, w);
            assert(wm.vals == vals && weighted.vals == vals);
            assert(weighted.mid == weighted_reference.mid);
            assert(weighted.zero_sum == weighted_reference.zero_sum);
            assert(weighted.base_sum == weighted_reference.base_sum);
            for (int step = 0; step < 100; ++step) {
                int l = rng() % (n + 1), r = rng() % (n + 1);
                if (l > r) swap(l, r);
                T x = step % 3 == 0 ? numeric_limits<T>::lowest() : step % 3 == 1 ? numeric_limits<T>::max() : T(rng());
                int count = 0, inclusive = 0;
                long long sum = 0;
                for (int i = l; i < r; ++i) {
                    if (v[i] < x) ++count, sum += w[i];
                    if (v[i] <= x) ++inclusive;
                }
                auto result = weighted.count_sum_less(l, r, x);
                assert(result.count == count && result.sum == sum);
                auto indexed = weighted_reference.count_sum_less(l, r, x);
                assert(indexed.count == count && indexed.sum == sum);
                assert(wm.count_less(l, r, x) == count);
                assert(reference.count_less(l, r, x) == count);
                assert(reference.freq(l, r, x) == inclusive - count);
                assert(wm.count_less_equal(l, r, x) == inclusive);
                if (l < r) {
                    vector<T> sorted(v.begin() + l, v.begin() + r);
                    sort(sorted.begin(), sorted.end());
                    int k = rng() % (r - l);
                    assert(wm.kth_smallest(l, r, k) == sorted[k]);
                    assert(reference.kth_smallest(l, r, k) == sorted[k]);
                    assert(weighted.kth_smallest(l, r, k) == sorted[k]);
                    assert(weighted_reference.kth_smallest(l, r, k) == sorted[k]);
                }
            }
            assert(v == original && w == original_weights);
        }
    }
}

struct Key {
    int value;
    bool operator<(const Key &other) const { return value < other.value; }
};

template<class T>
inline void check_integer_ranks() {
    mt19937_64 rng(100452);
    vector<int> rank;
    vector<T> vals;
    for (int n : {0, 1, 2, 31, 257, 1023, 1024, 1025, 2048, 65535, 65536, 65537, 0}) {
        for (int t = 0; t < 7; ++t) {
            vector<T> v(n);
            for (int i = 0; i < n; ++i) {
                if (t == 0) v[i] = T(rng());
                if (t == 1) v[i] = T(i / 7);
                if (t == 2) v[i] = T(n - i);
                if (t == 3) v[i] = T(rng() % (n + 1));
                if (t == 4) v[i] = T(rng() % 5 - 2);
                if (t == 5) v[i] = T(i % 2 ? numeric_limits<T>::min() : numeric_limits<T>::max());
            }
            if (t == 1) sort(v.begin(), v.end());
            if (t == 6 && n >= 3) {
                v[0] = 1;
                v[n - 1] = T(n + 1);
            }
            if (n > 1 && t == 3) {
                v[0] = T(n);
                v[1] = 0;
            }
            wavelet_matrix_detail::compress_values(v, rank, vals);
            auto sorted = v;
            sort(sorted.begin(), sorted.end());
            sorted.erase(unique(sorted.begin(), sorted.end()), sorted.end());
            assert(vals == sorted && rank.size() == v.size());
            for (int i = 0; i < n; ++i) {
                assert(0 <= rank[i] && rank[i] < (int)sorted.size());
                assert(sorted[rank[i]] == v[i]);
            }
        }
    }
}

int main() {
    check_integer_ranks<signed char>();
    check_integer_ranks<unsigned short>();
    check_integer_ranks<int>();
    check_integer_ranks<long long>();
    check_integer_ranks<unsigned long long>();
    check_compression<int>();
    check_compression<unsigned>();
    check_compression<long long>();
    check_compression<unsigned long long>();
    vector<Key> keys{{2}, {1}, {2}, {0}};
    WaveletMatrix<Key> wm(keys);
    WeightedWaveletMatrix<Key, long long> weighted(keys, {10, -5, 7, 3});
    assert(wm.kth_smallest(0, 4, 2).value == 2);
    assert(wm.count_less(0, 4, Key{2}) == 2);
    assert(wm.count_less_equal(0, 4, Key{2}) == 4);
    Key value{-1};
    bool found = wm.majority(0, 4, value);
    assert(!found && value.value == -1);
    found = wm.majority(0, 3, value);
    assert(found && value.value == 2);
    assert(weighted.count_sum_less(0, 4, Key{2}).sum == -2);
    assert(weighted.freq(0, 4, Key{2}) == 2);
    assert(weighted.range_sum(0, 4, Key{1}, Key{2}) == -5);
}
