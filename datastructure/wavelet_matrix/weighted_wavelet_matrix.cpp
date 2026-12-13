#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WEIGHTED_WAVELET_MATRIX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WEIGHTED_WAVELET_MATRIX_CPP

#if defined(__GNUC__) && defined(__x86_64__)
#include <immintrin.h>
#endif

template <class T, class U>
struct WeightedWaveletMatrix {
    struct CountSum {
        int count;
        U sum;
    };

    struct KthResult {
        T value;
        U sum;
    };

    class Cursor {
        friend struct WeightedWaveletMatrix;

        const WeightedWaveletMatrix *owner_;
        int depth_, l_, r_, value_index_;
        size_t sum_offset_;
        CountSum all_;

        Cursor(const WeightedWaveletMatrix *owner, int depth, int l, int r,
               int value_index, size_t sum_offset, CountSum all)
            : owner_(owner), depth_(depth), l_(l), r_(r), value_index_(value_index),
              sum_offset_(sum_offset), all_(all) {}

    public:
        int count() const { return all_.count; }
        const U &sum() const { return all_.sum; }
        const CountSum &info() const { return all_; }
        bool empty() const { return all_.count == 0; }
        bool is_leaf() const { return depth_ == owner_->lg; }

        const T &value() const {
            assert(is_leaf() && !empty());
            return owner_->vals[value_index_];
        }
    };

    struct Children {
        Cursor low;
        Cursor high;
    };

    int n, lg, blocks;
    vector<int> mid;
    vector<unsigned long long> bit;
    vector<int> pref;
    vector<U> zero_sum;
    vector<U> base_sum;
    vector<U> leaf_sum;
    vector<T> vals;

    WeightedWaveletMatrix() : n(0), lg(0), blocks(0) {}
    WeightedWaveletMatrix(const vector<T> &v, const vector<U> &w) { build(v, w); }

    static inline void rank1_pair(const unsigned long long *row, const int *row_pref, int l, int r, int &l1, int &r1) {
        int l_block = l >> 6;
        l1 = row_pref[l_block];
        int l_rem = l & 63;
        if (l_rem) l1 += __builtin_popcountll(row[l_block] & ((1ULL << l_rem) - 1));

        int r_block = r >> 6;
        r1 = row_pref[r_block];
        int r_rem = r & 63;
        if (r_rem) r1 += __builtin_popcountll(row[r_block] & ((1ULL << r_rem) - 1));
    }

#if defined(__GNUC__) && defined(__x86_64__)
    __attribute__((target("popcnt,bmi2")))
    static inline void rank1_pair_bmi2(const unsigned long long *row, const int *row_pref, int l, int r,
                                       int &l1, int &r1) {
        int l_block = l >> 6;
        l1 = row_pref[l_block] + __builtin_popcountll(__builtin_ia32_bzhi_di(row[l_block], l & 63));

        int r_block = r >> 6;
        r1 = row_pref[r_block] + __builtin_popcountll(__builtin_ia32_bzhi_di(row[r_block], r & 63));
    }
#endif

    template <class X>
    static auto encode_key(X x) -> typename make_unsigned<X>::type {
        using Key = typename make_unsigned<X>::type;
        Key key = static_cast<Key>(x);
        if constexpr (is_signed<X>::value) key ^= (Key(1) << (sizeof(X) * 8 - 1));
        return key;
    }

    void compress_generic(const vector<T> &v, vector<int> &cur) {
        vector<pair<T, int>> ord(n);
        for (int i = 0; i < n; ++i) ord[i] = {v[i], i};
        sort(ord.begin(), ord.end(), [](const pair<T, int> &a, const pair<T, int> &b) {
            return a.first < b.first;
        });
        vals.clear();
        vals.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (vals.empty() || vals.back() < ord[i].first || ord[i].first < vals.back()) {
                vals.push_back(ord[i].first);
            }
            cur[ord[i].second] = (int)vals.size() - 1;
        }
    }

    void compress_small_integral(const vector<T> &v, vector<int> &cur) {
        if (all_of(v.begin(), v.end(), [&](T x) { return x == v[0]; })) {
            vals.assign(1, v[0]);
            fill(cur.begin(), cur.end(), 0);
        } else compress_generic(v, cur);
    }

    void compress_integral(const vector<T> &v, vector<int> &cur) {
        using Key = typename make_unsigned<T>::type;
        vector<Key> keys(n);
        vector<int> ord(n), buf(n);
        Key min_key = encode_key(v[0]);
        Key max_key = min_key;
        for (int i = 0; i < n; ++i) {
            keys[i] = encode_key(v[i]);
            ord[i] = i;
            min_key = min(min_key, keys[i]);
            max_key = max(max_key, keys[i]);
        }

        const int B = 16;
        const int MASK = (1 << B) - 1;
        const int bucket_count = 1 << B;
        auto pass_count = [&](Key x) {
            int passes = 0;
            while (x) {
                ++passes;
                x >>= B;
            }
            return passes;
        };
        int passes = pass_count(min_key ^ max_key);
        int normalized_passes = pass_count(max_key - min_key);
        if (normalized_passes < passes) {
            for (int i = 0; i < n; ++i) keys[i] -= min_key;
            passes = normalized_passes;
        }

        vector<int> cnt(passes ? bucket_count : 0);
        for (int pass = 0; pass < passes; ++pass) {
            fill(cnt.begin(), cnt.end(), 0);
            int shift = pass * B;
            for (int i = 0; i < n; ++i) ++cnt[(keys[ord[i]] >> shift) & MASK];
            int sum = 0;
            for (int i = 0; i < bucket_count; ++i) {
                int count = cnt[i];
                cnt[i] = sum;
                sum += count;
            }
            for (int i = 0; i < n; ++i) {
                int id = ord[i];
                buf[cnt[(keys[id] >> shift) & MASK]++] = id;
            }
            ord.swap(buf);
        }

        vals.clear();
        vals.reserve(n);
        bool has_prev = false;
        Key prev = 0;
        for (int i = 0; i < n; ++i) {
            int id = ord[i];
            if (!has_prev || keys[id] != prev) {
                vals.push_back(v[id]);
                prev = keys[id];
                has_prev = true;
            }
            cur[id] = (int)vals.size() - 1;
        }
    }

    void compress_values(const vector<T> &v, vector<int> &cur) {
        if constexpr (is_integral<T>::value && sizeof(T) <= 8) {
            if (n <= 1024) compress_small_integral(v, cur);
            else compress_integral(v, cur);
        }
        else compress_generic(v, cur);
    }

private:
#if defined(__GNUC__) && defined(__x86_64__)
    __attribute__((target("avx512f,avx512vl,popcnt")))
    void build_level_avx512(const int *cur, const long long *w, int shift,
                            unsigned long long *row, int *row_pref,
                            int *nxt, long long *nxt_w) const {
        __m512i mask_bit = _mm512_set1_epi32(1 << shift);
        for (int block = 0; block < blocks; ++block) {
            int begin = block << 6, end = min(begin + 64, n);
            unsigned long long word = 0;
            int i = begin;
            for (; i + 16 <= end; i += 16) {
                __m512i x = _mm512_loadu_si512(cur + i);
                word |= (unsigned long long)_mm512_test_epi32_mask(x, mask_bit) << (i - begin);
            }
            for (; i < end; ++i) word |= (unsigned long long)((cur[i] >> shift) & 1) << (i - begin);
            row[block] = word;
            row_pref[block + 1] = row_pref[block] + __builtin_popcountll(word);
        }
        int zero_cnt = n - row_pref[blocks];
        int zi = 0, oi = zero_cnt;
        int i = 0;
        for (; i + 8 <= n; i += 8) {
            __mmask8 mask = row[i >> 6] >> (i & 63);
            __m256i x = _mm256_loadu_si256((const __m256i *)(cur + i));
            __m512i y = _mm512_loadu_si512(w + i);
            _mm256_mask_compressstoreu_epi32(nxt + zi, ~mask, x);
            _mm256_mask_compressstoreu_epi32(nxt + oi, mask, x);
            _mm512_mask_compressstoreu_epi64(nxt_w + zi, ~mask, y);
            _mm512_mask_compressstoreu_epi64(nxt_w + oi, mask, y);
            int count = __builtin_popcount(mask);
            oi += count;
            zi += 8 - count;
        }
        for (; i < n; ++i) {
            int dst = ((row[i >> 6] >> (i & 63)) & 1) ? oi++ : zi++;
            nxt[dst] = cur[i];
            nxt_w[dst] = w[i];
        }
    }
#endif

public:
    void build_from_index_internal(vector<int> cur, const vector<U> &w) {
        n = (int)cur.size();
        base_sum.assign(n + 1, U());
        for (int i = 0; i < n; ++i) base_sum[i + 1] = base_sum[i] + w[i];

        if (n == 0) {
            lg = 0;
            blocks = 0;
            mid.clear();
            bit.clear();
            pref.clear();
            zero_sum.clear();
            leaf_sum.clear();
            return;
        }

        int m = (int)vals.size();
        lg = 0;
        while ((1LL << lg) < m) ++lg;
        if (lg == 0) lg = 1;
        blocks = (n + 63) >> 6;
        vector<U> cur_w = w;

        mid.assign(lg, 0);
        bit.assign(lg * blocks + 1, 0);
        pref.assign(lg * (blocks + 1), 0);
        size_t sum_size = lg;
        for (int x : cur) sum_size += lg - __builtin_popcount((unsigned)x);
        zero_sum.assign(sum_size, U());
        vector<int> nxt(n);
        vector<U> nxt_w(n);

        auto *row_zero_sum = zero_sum.data();
        for (int d = 0, shift = lg - 1; d < lg; ++d, --shift) {
            auto *row = bit.data() + d * blocks;
            auto *row_pref = pref.data() + d * (blocks + 1);
#if defined(__GNUC__) && defined(__x86_64__)
            bool built = false;
            if constexpr (is_same<U, long long>::value) {
                if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vl") &&
                    __builtin_cpu_supports("popcnt")) {
                    build_level_avx512(cur.data(), cur_w.data(), shift, row, row_pref, nxt.data(), nxt_w.data());
                    built = true;
                }
            }
            if (!built)
#endif
            {
                for (int i = 0; i < n; ++i) {
                    row[i >> 6] |= (unsigned long long)((cur[i] >> shift) & 1) << (i & 63);
                }
                for (int i = 0; i < blocks; ++i) row_pref[i + 1] = row_pref[i] + __builtin_popcountll(row[i]);
                int zero_cnt = n - row_pref[blocks];
                int zi = 0, oi = zero_cnt;
                for (int i = 0; i < n; ++i) {
                    int x = cur[i];
                    int b = (x >> shift) & 1;
                    int dst = b ? oi : zi;
                    nxt[dst] = x;
                    nxt_w[dst] = cur_w[i];
                    zi += b ^ 1;
                    oi += b;
                }
            }
            int zero_cnt = n - row_pref[blocks];
            mid[d] = zero_cnt;
            for (int i = 0; i < zero_cnt; ++i) row_zero_sum[i + 1] = row_zero_sum[i] + nxt_w[i];
            cur.swap(nxt);
            cur_w.swap(nxt_w);
            row_zero_sum += zero_cnt + 1;
        }
        leaf_sum.assign(n + 1, U());
        for (int i = 0; i < n; ++i) leaf_sum[i + 1] = leaf_sum[i] + cur_w[i];
    }

    void build(const vector<T> &v, const vector<U> &w) {
        n = (int)v.size();
        if (n == 0) {
            lg = 0;
            blocks = 0;
            vals.clear();
            mid.clear();
            bit.clear();
            pref.clear();
            zero_sum.clear();
            leaf_sum.clear();
            base_sum.assign(1, U());
            return;
        }

        vector<int> cur(n);
        compress_values(v, cur);
        build_from_index_internal(move(cur), w);
    }

    void build_from_index(const vector<int> &idx, const vector<T> &sorted_vals, const vector<U> &w) {
        vals = sorted_vals;
        build_from_index_internal(idx, w);
    }

private:
    template <bool NeedSum>
    CountSum query_less_index_fallback(int l, int r, int xi) const {
        const int *mid_data = mid.data();
        const auto *bit_data = bit.data();
        const int *pref_data = pref.data();
        const U *zero_sum_data = zero_sum.data();
        CountSum res{0, U()};
        for (int d = 0, shift = lg - 1; d < lg; ++d, --shift) {
            int l1, r1;
            rank1_pair(bit_data, pref_data, l, r, l1, r1);
            int l0 = l - l1, r0 = r - r1;
            if ((xi >> shift) & 1) {
                res.count += r0 - l0;
                if constexpr (NeedSum) res.sum += zero_sum_data[r0] - zero_sum_data[l0];
                l = mid_data[d] + l1;
                r = mid_data[d] + r1;
            }
            else {
                l = l0;
                r = r0;
            }
            if (l == r) break;
            bit_data += blocks;
            pref_data += blocks + 1;
            zero_sum_data += mid_data[d] + 1;
        }
        return res;
    }

#if defined(__GNUC__) && defined(__x86_64__)
    template <bool NeedSum>
    __attribute__((target("popcnt,bmi2")))
    CountSum query_less_index_bmi2(int l, int r, int xi) const {
        const int *mid_data = mid.data();
        const auto *bit_data = bit.data();
        const int *pref_data = pref.data();
        const U *zero_sum_data = zero_sum.data();
        CountSum res{0, U()};
        for (int d = 0, shift = lg - 1; d < lg; ++d, --shift) {
            int l1, r1;
            rank1_pair_bmi2(bit_data, pref_data, l, r, l1, r1);
            int l0 = l - l1, r0 = r - r1;
            if ((xi >> shift) & 1) {
                res.count += r0 - l0;
                if constexpr (NeedSum) res.sum += zero_sum_data[r0] - zero_sum_data[l0];
                l = mid_data[d] + l1;
                r = mid_data[d] + r1;
            }
            else {
                l = l0;
                r = r0;
            }
            if (l == r) break;
            bit_data += blocks;
            pref_data += blocks + 1;
            zero_sum_data += mid_data[d] + 1;
        }
        return res;
    }
#endif

public:
    Cursor range_cursor(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        return Cursor(this, 0, l, r, 0, 0,
                      {r - l, n ? base_sum[r] - base_sum[l] : U()});
    }

    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this && !cur.is_leaf());
        const auto *row = bit.data() + cur.depth_ * blocks;
        const int *row_pref = pref.data() + cur.depth_ * (blocks + 1);
        int l1, r1;
        rank1_pair(row, row_pref, cur.l_, cur.r_, l1, r1);
        int l0 = cur.l_ - l1, r0 = cur.r_ - r1;
        CountSum low{r0 - l0, zero_sum[cur.sum_offset_ + r0] - zero_sum[cur.sum_offset_ + l0]};
        CountSum high{cur.count() - low.count, cur.sum() - low.sum};
        int depth = cur.depth_ + 1, prefix = cur.value_index_ << 1;
        size_t offset = cur.sum_offset_ + mid[cur.depth_] + 1;
        return {
            Cursor(this, depth, l0, r0, prefix, offset, low),
            Cursor(this, depth, mid[cur.depth_] + l1, mid[cur.depth_] + r1,
                   prefix | 1, offset, high)
        };
    }

    KthResult kth_smallest_with_sum(int l, int r, int k) const {
        assert(0 <= k && k < r - l);
        auto cur = range_cursor(l, r);
        U sum{};
        while (!cur.is_leaf()) {
            auto children = split(cur);
            if (k < children.low.count()) {
                cur = children.low;
            } else {
                k -= children.low.count();
                sum += children.low.sum();
                cur = children.high;
            }
        }
        sum += leaf_sum[cur.l_ + k + 1] - leaf_sum[cur.l_];
        return {cur.value(), sum};
    }

    T weighted_kth(int l, int r, U k) const {
        auto cur = range_cursor(l, r);
        assert(U{} <= k && k < cur.sum());
        while (!cur.is_leaf()) {
            auto children = split(cur);
            if (k < children.low.sum()) {
                cur = children.low;
            } else {
                k -= children.low.sum();
                cur = children.high;
            }
        }
        return cur.value();
    }

    T kth_smallest(int l, int r, int k) const {
        return kth_smallest_with_sum(l, r, k).value;
    }

    T kth_largest(int l, int r, int k) const {
        assert(0 <= k && k < r - l);
        return kth_smallest(l, r, r - l - 1 - k);
    }

    U sum_k_smallest(int l, int r, int k) const {
        assert(0 <= k && k <= r - l);
        if (k == 0) return U();
        if (k == r - l) return base_sum[r] - base_sum[l];
        return kth_smallest_with_sum(l, r, k - 1).sum;
    }

    CountSum count_sum_less_index(int l, int r, int xi) const {
        if (xi <= 0 || l >= r || n == 0) return {0, U()};
        if (xi >= (int)vals.size()) return {r - l, base_sum[r] - base_sum[l]};
#if defined(__GNUC__) && defined(__x86_64__)
        if (__builtin_cpu_supports("popcnt") && __builtin_cpu_supports("bmi2")) {
            return query_less_index_bmi2<true>(l, r, xi);
        }
#endif
        return query_less_index_fallback<true>(l, r, xi);
    }

    int count_less_index(int l, int r, int xi) const {
        if (xi <= 0 || l >= r || n == 0) return 0;
        if (xi >= (int)vals.size()) return r - l;
#if defined(__GNUC__) && defined(__x86_64__)
        if (__builtin_cpu_supports("popcnt") && __builtin_cpu_supports("bmi2")) {
            return query_less_index_bmi2<false>(l, r, xi).count;
        }
#endif
        return query_less_index_fallback<false>(l, r, xi).count;
    }

    CountSum count_sum_less(int l, int r, const T &x) const {
        int xi = (int)(lower_bound(vals.begin(), vals.end(), x) - vals.begin());
        return count_sum_less_index(l, r, xi);
    }

    CountSum count_sum_less_equal(int l, int r, const T &x) const {
        int xi = (int)(upper_bound(vals.begin(), vals.end(), x) - vals.begin());
        return count_sum_less_index(l, r, xi);
    }

    int count_less(int l, int r, const T &x) const {
        int xi = (int)(lower_bound(vals.begin(), vals.end(), x) - vals.begin());
        return count_less_index(l, r, xi);
    }

    int count_less_equal(int l, int r, const T &x) const {
        int xi = (int)(upper_bound(vals.begin(), vals.end(), x) - vals.begin());
        return count_less_index(l, r, xi);
    }

    U sum_less(int l, int r, const T &x) const {
        return count_sum_less(l, r, x).sum;
    }

    U sum_less_equal(int l, int r, const T &x) const {
        return count_sum_less_equal(l, r, x).sum;
    }

    CountSum count_sum_equal(int l, int r, const T &x) const {
        auto hi = count_sum_less_equal(l, r, x);
        auto lo = count_sum_less(l, r, x);
        return {hi.count - lo.count, hi.sum - lo.sum};
    }

    int freq(int l, int r, const T &x) const {
        return count_less_equal(l, r, x) - count_less(l, r, x);
    }

    U sum_equal(int l, int r, const T &x) const {
        return count_sum_equal(l, r, x).sum;
    }

    CountSum range_count_sum(int l, int r, const T &lower, const T &upper) const {
        if (l >= r || !(lower < upper)) return {0, U()};
        auto hi = count_sum_less(l, r, upper);
        auto lo = count_sum_less(l, r, lower);
        return {hi.count - lo.count, hi.sum - lo.sum};
    }

    int range_freq(int l, int r, const T &lower, const T &upper) const {
        if (l >= r || !(lower < upper)) return 0;
        return count_less(l, r, upper) - count_less(l, r, lower);
    }

    U range_sum(int l, int r, const T &lower, const T &upper) const {
        return range_count_sum(l, r, lower, upper).sum;
    }
};

/**
 * @brief 重み付きWavelet Matrix(Weighted Wavelet Matrix)
 */

#endif
