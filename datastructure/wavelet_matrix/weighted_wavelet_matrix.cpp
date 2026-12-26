#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WEIGHTED_WAVELET_MATRIX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WEIGHTED_WAVELET_MATRIX_CPP

#include "wavelet_matrix_common.cpp"
#if FIRIEXP_HAS_X86_SIMD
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
        CountSum all_;

        Cursor(const WeightedWaveletMatrix *owner, int depth, int l, int r,
               int value_index, CountSum all)
            : owner_(owner), depth_(depth), l_(l), r_(r), value_index_(value_index),
              all_(all) {}

    public:
        int count() const { return all_.count; }
        const U &sum() const { return all_.sum; }
        const CountSum &info() const { return all_; }
        bool empty() const { return all_.count == 0; }
        bool is_leaf() const { return depth_ == owner_->lg; }

        typename vector<T>::const_reference value() const {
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
    vector<T> vals;

    WeightedWaveletMatrix() : n(0), lg(0), blocks(0) {}
    WeightedWaveletMatrix(const vector<T> &v, const vector<U> &w) { build(v, w); }

private:
    using Key = unsigned long long;
    vector<int> start, tail;
    vector<size_t> offset;
    vector<U> weights;
    int height = 0;
    int shift_ = 0;

    void build_index() {
        start.clear();
        if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
            int m = vals.size();
            if (m < 2) return;
            Key base = vals[0], span = Key(vals.back()) - base;
            shift_ = 0;
            while ((span >> shift_) > vals.size() / 4 + 8) ++shift_;
            start.resize((span >> shift_) + 2);
            int j = 0;
            for (int i = 0; i < m; ++i) {
                int bucket = (Key(vals[i]) - base) >> shift_;
                while (j <= bucket) start[j++] = i;
            }
            start[j] = m;
        }
    }

    template<bool Upper = false>
    int bound(const T &x) const {
        auto a = vals.begin(), b = vals.end();
        if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
            if (!start.empty()) {
                if (x < vals[0]) return 0;
                Key i = (Key(x) - Key(vals[0])) >> shift_;
                if (i >= start.size() - 1) return vals.size();
                if (!shift_) return start[i + Upper];
                b = a + start[i + 1];
                a += start[i];
            }
        }
        if constexpr (Upper) return upper_bound(a, b, x) - vals.begin();
        else return lower_bound(a, b, x) - vals.begin();
    }

#if FIRIEXP_HAS_X86_SIMD
    __attribute__((target("avx512f,avx512vl,popcnt")))
    int scatter(const int *v, const long long *w, int shift, Key *row,
                int *next, long long *out, int &z, int &o) const {
        auto bitmask = _mm256_set1_epi32(1 << shift);
        int i = 0;
        for (; i <= n - 8; i += 8) {
            auto x = _mm256_loadu_si256((const __m256i *)(v + i));
            auto y = _mm512_loadu_si512(w + i);
            auto m = _mm256_test_epi32_mask(x, bitmask);
            row[i >> 6] |= Key(m) << (i & 63);
            _mm256_mask_compressstoreu_epi32(next + z, ~m, x);
            _mm256_mask_compressstoreu_epi32(next + o, m, x);
            _mm512_mask_compressstoreu_epi64(out + z, ~m, y);
            _mm512_mask_compressstoreu_epi64(out + o, m, y);
            int k = __builtin_popcount(m);
            o += k;
            z += 8 - k;
        }
        return i;
    }
#endif

    void build_indexed(vector<int> cur, const vector<U> &w) {
        assert(cur.size() == w.size() && max(cur.size(), vals.size()) < numeric_limits<int>::max());
        assert(adjacent_find(vals.begin(), vals.end(),
                             [](const T &a, const T &b) { return !(a < b); }) == vals.end());
        build_index();
        n = cur.size();
        int m = vals.size();
        lg = n > 0;
        while (n && (1LL << lg) < m) ++lg;
        blocks = (n >> 6) + bool(n & 63);
        mid.resize(lg);
        height = lg;
        vector<int> freq(m);
        for (int x : cur) {
            assert(0 <= x && x < m);
            ++freq[x];
        }
        for (int d = lg - 1; d >= 0; --d) {
            mid[d] = 0;
            int most = 0;
            for (int i = 0; i < m; i += 2) {
                mid[d] += freq[i];
                freq[i / 2] = freq[i] + (i + 1 < m ? freq[i + 1] : 0);
                most = max(most, freq[i / 2]);
            }
            if (lg - d >= 3 && most <= 24) height = d;
            m = (m + 1) / 2;
        }
        vector<int>().swap(freq);
        mid.resize(height);
        bit.assign(height * blocks + 1, 0);
        pref.assign(height * (blocks + 1), 0);
        base_sum.assign(n + 1, U());
        for (int i = 0; i < n; ++i) base_sum[i + 1] = base_sum[i] + w[i];
        offset.resize(height);
        size_t len = 0;
        for (int d = 0; d < height; ++d) {
            offset[d] = len;
            len += size_t(d + 1 == lg ? n : mid[d]) + 1;
        }
        zero_sum.assign(len, U());
        vector<U> cur_w = w, out(n);
        vector<int> next(n);
        for (int d = 0; d < height; ++d) {
            auto row = bit.data() + d * blocks;
            int shift = lg - d - 1, z = 0, o = mid[d], i = 0;
#if FIRIEXP_HAS_X86_SIMD
            if constexpr (is_same_v<U, long long>) {
                if (FIRIEXP_SIMD_HAS_AVX512F() && FIRIEXP_SIMD_HAS_AVX512VL() && FIRIEXP_SIMD_HAS_POPCNT())
                    i = scatter(cur.data(), cur_w.data(), shift, row, next.data(), out.data(), z, o);
            }
#endif
            for (; i < n; ++i) {
                int b = cur[i] >> shift & 1;
                row[i >> 6] |= Key(b) << (i & 63);
                int j = b ? o : z;
                next[j] = cur[i];
                out[j] = cur_w[i];
                o += b;
                z += 1 - b;
            }
            auto cnt = pref.data() + d * (blocks + 1);
            for (int j = 0; j < blocks; ++j) cnt[j + 1] = cnt[j] + wavelet_matrix_detail::popcount(row[j]);
            auto s = zero_sum.data() + offset[d];
            int k = shift ? z : n;
            for (int j = 0; j < k; ++j) s[j + 1] = s[j] + out[j];
            cur.swap(next);
            cur_w.swap(out);
        }
        if (height < lg) {
            tail.swap(cur);
            weights.swap(cur_w);
        } else {
            tail.clear();
            weights.clear();
        }
    }

public:
    void build(const vector<T> &v, const vector<U> &w) {
        vector<int> cur(v.size());
        wavelet_matrix_detail::compress_values(v, cur, vals);
        build_indexed(std::move(cur), w);
    }

    void build_from_index(const vector<int> &idx, const vector<T> &sorted_vals, const vector<U> &w) {
        vals = sorted_vals;
        build_indexed(idx, w);
    }

private:
    template<bool Sum, bool Equal, auto Rank>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    CountSum query_impl(int l, int r, int x) const {
        CountSum ans{0, U()};
        auto row = bit.data();
        auto cnt = pref.data();
        const U *from[32], *to[32];
        int end = height;
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (!Equal) end = min(height, lg - __builtin_ctz(x));
#endif
        int k = 0;
        for (int d = 0; d < end; ++d) {
            int l1, r1;
            Rank(row, cnt, l, r, l1, r1);
            int a = l - l1, b = r - r1;
            int h = -(x >> (lg - d - 1) & 1);
            if constexpr (!Equal) {
                ans.count += (b - a) & h;
                if constexpr (Sum) {
                    auto s = zero_sum.data() + offset[d];
                    from[k] = s + a;
                    to[k] = s + b;
                    k -= h;
                }
            }
            l = (a & ~h) | ((mid[d] + l1) & h);
            r = (b & ~h) | ((mid[d] + r1) & h);
            if (l == r) break;
            row += blocks;
            cnt += blocks + 1;
        }
        if (lg > height && end == height) {
            for (int i = l; i < r; ++i) {
                bool take = Equal ? tail[i] == x : tail[i] < x;
                ans.count += take;
                if constexpr (Sum) ans.sum += take ? weights[i] : U();
            }
        } else if constexpr (Equal) {
            ans.count = r - l;
            if constexpr (Sum) {
                auto leaf = zero_sum.end() - (n + 1);
                ans.sum = leaf[r] - leaf[l];
            }
        }
        if constexpr (Sum && !Equal)
            for (int i = 0; i < k; ++i) ans.sum += *to[i] - *from[i];
        return ans;
    }

#if FIRIEXP_HAS_X86_SIMD
    template<bool Sum, bool Equal>
    __attribute__((target("popcnt,bmi2")))
    CountSum query_bmi2(int l, int r, int x) const {
        return query_impl<Sum, Equal, wavelet_matrix_detail::rank1_pair_bmi2>(l, r, x);
    }
#endif

    template<bool Sum, bool Equal = false>
    CountSum query(int l, int r, int x) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r) return {0, U()};
        if constexpr (!Equal) {
            if (x <= 0) return {0, U()};
            if (x >= (int)vals.size()) return {r - l, Sum ? base_sum[r] - base_sum[l] : U()};
        }
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT() && FIRIEXP_SIMD_HAS_BMI2()) return query_bmi2<Sum, Equal>(l, r, x);
#endif
        return query_impl<Sum, Equal, wavelet_matrix_detail::rank1_pair<false, true>>(l, r, x);
    }

    template<bool Sum>
    CountSum equal(int l, int r, const T &x) const {
        assert(0 <= l && l <= r && r <= n);
        int i = bound(x);
        if (i == (int)vals.size() || x < vals[i]) return {0, U()};
        return query<Sum, true>(l, r, i);
    }

public:
    Cursor range_cursor(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        return Cursor(this, 0, l, r, 0, {r - l, n ? base_sum[r] - base_sum[l] : U()});
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this && !cur.is_leaf());
        int d = cur.depth_, x = cur.value_index_ << 1;
        int l = cur.l_, r = cur.r_, a = l, b = r;
        CountSum low{};
        if (d < height) {
            int i, j;
            wavelet_matrix_detail::rank1_pair<true, true>(bit.data() + d * blocks,
                pref.data() + d * (blocks + 1), l, r, i, j);
            a -= i;
            b -= j;
            auto s = zero_sum.data() + offset[d];
            low = {b - a, s[b] - s[a]};
            l = mid[d] + i;
            r = mid[d] + j;
        } else {
            for (int i = l; i < r; ++i) if (tail[i] >> (lg - d - 1) == x) {
                ++low.count;
                low.sum += weights[i];
            }
        }
        CountSum high{cur.count() - low.count, cur.sum() - low.sum};
        return {Cursor(this, d + 1, a, b, x, low), Cursor(this, d + 1, l, r, x | 1, high)};
    }

    KthResult kth_smallest_with_sum(int l, int r, int k) const {
        auto cur = range_cursor(l, r);
        assert(0 <= k && k < cur.count());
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
        if (height < lg) {
            for (int i = cur.l_; k >= 0; ++i) if (tail[i] == cur.value_index_) {
                sum += weights[i];
                --k;
            }
        } else {
            auto leaf_sum = zero_sum.end() - (n + 1);
            sum += leaf_sum[cur.l_ + k + 1] - leaf_sum[cur.l_];
        }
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

    T kth_smallest(int l, int r, int k) const { return kth_smallest_with_sum(l, r, k).value; }

    T kth_largest(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= n && 0 <= k && k < r - l);
        return kth_smallest(l, r, r - l - 1 - k);
    }

    U sum_k_smallest(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= n && 0 <= k && k <= r - l);
        if (k == 0) return U();
        if (k == r - l) return base_sum[r] - base_sum[l];
        return kth_smallest_with_sum(l, r, k - 1).sum;
    }

    CountSum count_sum_less_index(int l, int r, int xi) const { return query<true>(l, r, xi); }

    int count_less_index(int l, int r, int xi) const { return query<false>(l, r, xi).count; }

    CountSum count_sum_less(int l, int r, const T &x) const { return count_sum_less_index(l, r, bound(x)); }

    CountSum count_sum_less_equal(int l, int r, const T &x) const { return count_sum_less_index(l, r, bound<true>(x)); }

    int count_less(int l, int r, const T &x) const { return count_less_index(l, r, bound(x)); }

    int count_less_equal(int l, int r, const T &x) const { return count_less_index(l, r, bound<true>(x)); }

    U sum_less(int l, int r, const T &x) const { return count_sum_less(l, r, x).sum; }

    U sum_less_equal(int l, int r, const T &x) const { return count_sum_less_equal(l, r, x).sum; }

    CountSum count_sum_equal(int l, int r, const T &x) const { return equal<true>(l, r, x); }

    int freq(int l, int r, const T &x) const { return equal<false>(l, r, x).count; }

    U sum_equal(int l, int r, const T &x) const { return count_sum_equal(l, r, x).sum; }

    CountSum range_count_sum(int l, int r, const T &lower, const T &upper) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r || !(lower < upper)) return {0, U()};
        auto hi = count_sum_less(l, r, upper);
        auto lo = count_sum_less(l, r, lower);
        return {hi.count - lo.count, hi.sum - lo.sum};
    }

    bool prev_value(int l, int r, const T &upper, T &res) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r) return false;
        int k = count_less(l, r, upper);
        if (!k) return false;
        res = kth_smallest(l, r, k - 1);
        return true;
    }

    bool next_value(int l, int r, const T &lower, T &res) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r) return false;
        int k = count_less(l, r, lower);
        if (k == r - l) return false;
        res = kth_smallest(l, r, k);
        return true;
    }

    int range_freq(int l, int r, const T &lower, const T &upper) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r || !(lower < upper)) return 0;
        return count_less(l, r, upper) - count_less(l, r, lower);
    }

    U range_sum(int l, int r, const T &lower, const T &upper) const { return range_count_sum(l, r, lower, upper).sum; }
};

/**
 * @brief 重み付きWavelet Matrix(Weighted Wavelet Matrix)
 */

#endif
