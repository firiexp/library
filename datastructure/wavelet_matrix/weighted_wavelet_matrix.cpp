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
    vector<U> zero_sum;
    vector<U> base_sum;
    vector<T> vals;

    WeightedWaveletMatrix() : n(0), lg(0), blocks(0) {}
    WeightedWaveletMatrix(const vector<T> &v, const vector<U> &w) { build(v, w); }

private:
    using Key = unsigned long long;

    struct Block {
        Key hi, lo;
        int before[4];
    };

    struct Row {
        int pos[4];
        size_t base, second;
    };

    vector<Block> bit;
    vector<Row> rows;
    vector<int> start, tail;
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
            if (span == vals.size() - 1) return;
            while ((span >> shift_) > vals.size() / 8 + 8) ++shift_;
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
            if (vals.size() >= 2) {
                if (x < vals[0]) return 0;
                Key i = (Key(x) - Key(vals[0])) >> shift_;
                if (start.empty()) return i >= vals.size() ? vals.size() : i + Upper;
                if (i >= start.size() - 1) return vals.size();
                if (!shift_) return start[i + Upper];
                b = a + start[i + 1];
                a += start[i];
                if (b - a <= 32) {
                    int k = a - vals.begin();
                    for (; a != b; ++a) k += Upper ? !(x < *a) : *a < x;
                    return k;
                }
            }
        }
        if constexpr (Upper) return upper_bound(a, b, x) - vals.begin();
        else return lower_bound(a, b, x) - vals.begin();
    }

    void build_indexed(vector<int> cur, const vector<U> &w) {
        assert(cur.size() == w.size() && max(cur.size(), vals.size()) < numeric_limits<int>::max());
        assert(adjacent_find(vals.begin(), vals.end(),
                             [](const T &a, const T &b) { return !(a < b); }) == vals.end());
        build_index();
        n = cur.size();
        int m = vals.size();
        lg = n > 0;
        while (n && (1LL << lg) < m) ++lg;
        blocks = (n >> 6) + 1;
        mid.resize(lg);
        height = lg;
        vector<int> freq(m);
        int first[32]{};
        for (int x : cur) {
            assert(0 <= x && x < m);
            ++freq[x];
        }
        int scan_limit = 24;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (is_integral_v<U> && sizeof(U) == 8)
            if (n >= 4096 && FIRIEXP_SIMD_HAS_AVX2()) scan_limit = 576;
#endif
        for (int d = lg - 1; d >= 0; --d) {
            mid[d] = 0;
            int most = 0;
            for (int i = 0; i < m; i += 2) {
                mid[d] += freq[i];
                if (!(i & 2)) first[d] += freq[i];
                freq[i / 2] = freq[i] + (i + 1 < m ? freq[i + 1] : 0);
                most = max(most, freq[i / 2]);
            }
            if (!(d & 1) && lg - d >= 3 && most <= scan_limit) height = d;
            m = (m + 1) / 2;
        }
        vector<int>().swap(freq);
        mid.resize(height);
        int levels = (height + 1) / 2;
        bit.assign(size_t(levels) * blocks, {});
        base_sum.resize(n + 1);
        rows.resize(levels);
        size_t len = 0;
        for (int d = 0; d < height; d += 2) {
            Row &z = rows[d / 2];
            z.base = len;
            len += size_t(d + 1 == lg ? n : mid[d]) + 1;
            z.second = d + 1 < height ? len : z.base;
            if (d + 1 < height) len += size_t(d + 2 == lg ? n : mid[d + 1]) + 1;
        }
        zero_sum.assign(len, U());
        weights.resize(n);
        const U *cur_w = w.data();
        tail.resize(n);
        for (int d = 0; d < height; d += 2) {
            U *out = ((levels - d / 2) & 1) ? weights.data() : base_sum.data();
            auto row = bit.data() + (d / 2) * blocks;
            Row &z = rows[d / 2];
            int shift = lg - d - 1;
            z.pos[0] = 0;
            z.pos[2] = shift ? first[d + 1] : mid[d];
            z.pos[1] = shift ? mid[d + 1] : n;
            z.pos[3] = z.pos[1] + (mid[d] - z.pos[2]);
            auto s = zero_sum.data() + z.base;
            int zeros = 0, pos[4];
            copy_n(z.pos, 4, pos);
            for (int block = 0; block < blocks; ++block) {
                auto &b = row[block];
                copy_n(pos, 4, b.before);
                Key h = 0, l = 0;
                int begin = block << 6;
                for (int i = begin, end = begin + min(64, n - begin); i < end; ++i) {
                    int c = (unsigned(cur[i]) << 1 >> shift) & 3;
                    h |= Key(c >> 1) << (i & 63);
                    l |= Key(c & 1) << (i & 63);
                    int j = pos[c]++;
                    tail[j] = cur[i];
                    out[j] = cur_w[i];
                    s[zeros] = cur_w[i];
                    zeros += c < 2;
                }
                b.hi = h;
                b.lo = l;
            }
            U total{};
            for (int i = 0; i < zeros; ++i) {
                U value = s[i];
                s[i] = total;
                total = total + value;
            }
            s[zeros] = total;
            assert(zeros == mid[d]);
            if (d + 1 < height) {
                auto t = zero_sum.data() + z.second;
                int k = d + 2 == lg ? n : mid[d + 1];
                for (int i = 0; i < k; ++i) t[i + 1] = t[i] + out[i];
            } else if (d + 1 == lg) {
                for (int i = zeros; i < n; ++i) s[i + 1] = s[i] + out[i];
            }
            cur.swap(tail);
            cur_w = out;
        }
        if (height < lg) {
            tail.swap(cur);
            if (!levels) weights = w;
        } else {
            vector<int>().swap(tail);
            vector<U>().swap(weights);
        }
        base_sum[0] = U{};
        for (int i = 0; i < n; ++i) base_sum[i + 1] = base_sum[i] + w[i];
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
#if FIRIEXP_HAS_X86_SIMD
    template<bool Sum, bool Equal>
    __attribute__((target("avx2")))
    CountSum scan8(int l, int r, int x, int shift) const {
        auto key = _mm256_set1_epi32(x);
        auto sum = _mm256_setzero_si256(), count = sum;
        int i = l;
        for (; i <= r - 8; i += 8) {
            auto v = _mm256_loadu_si256((const __m256i *)(tail.data() + i));
            if constexpr (Equal) v = _mm256_srl_epi32(v, _mm_cvtsi32_si128(shift));
            auto mask = Equal ? _mm256_cmpeq_epi32(v, key) : _mm256_cmpgt_epi32(key, v);
            count = _mm256_sub_epi32(count, mask);
            if constexpr (Sum) {
                auto a = _mm256_cvtepi32_epi64(_mm256_castsi256_si128(mask));
                auto b = _mm256_cvtepi32_epi64(_mm256_extracti128_si256(mask, 1));
                auto p = weights.data() + i;
                sum = _mm256_add_epi64(sum, _mm256_and_si256(a, _mm256_loadu_si256((const __m256i *)p)));
                sum = _mm256_add_epi64(sum, _mm256_and_si256(b, _mm256_loadu_si256((const __m256i *)(p + 4))));
            }
        }
        alignas(32) int counters[8];
        _mm256_store_si256((__m256i *)counters, count);
        auto pair_sum = _mm_add_epi64(_mm256_castsi256_si128(sum), _mm256_extracti128_si256(sum, 1));
        auto total = _mm_add_epi64(pair_sum, _mm_srli_si128(pair_sum, 8));
        CountSum res{0, U(_mm_cvtsi128_si64(total))};
        for (int c : counters) res.count += c;
        return res;
    }
#endif

    template<bool Sum, bool Equal>
    CountSum scan(int l, int r, int x, int shift = 0) const {
        CountSum res{};
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (is_integral_v<U> && sizeof(U) == 8) {
            if (r - l >= 8 && FIRIEXP_SIMD_HAS_AVX2()) {
                res = scan8<Sum, Equal>(l, r, x, shift);
                l = r - ((r - l) & 7);
            }
        }
#endif
        for (; l < r; ++l) {
            bool take = Equal ? tail[l] >> shift == x : tail[l] < x;
            res.count += take;
            if constexpr (Sum) {
                if constexpr (is_integral_v<U>) res.sum += weights[l] & -U(take);
                else res.sum += take ? weights[l] : U{};
            }
        }
        return res;
    }

    template<bool Sum, bool Equal>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    CountSum query_impl(int l, int r, int x) const {
        CountSum ans{0, U()};
        auto row = bit.data();
        const U *from[32], *to[32];
        int k = 0, end = height;
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (!Equal) end = min(height, lg - __builtin_ctz(unsigned(x)));
#endif
        for (int d = 0; d < end; d += 2) {
            const Row &z = rows[d / 2];
            unsigned c = (unsigned(x) << 1 >> (lg - d - 1)) & 3;
            int h = -int(c >> 1), low = -int(c & 1);
            const Block &left = row[l >> 6], &right = row[r >> 6];
            Key ml = (1ULL << (l & 63)) - 1, mr = (1ULL << (r & 63)) - 1;
            int i = left.before[c] + wavelet_matrix_detail::count_bits(
                    ml & ~(left.hi ^ h) & ~(left.lo ^ low));
            int j = right.before[c] + wavelet_matrix_detail::count_bits(
                    mr & ~(right.hi ^ h) & ~(right.lo ^ low));
            if constexpr (!Equal) {
                int a = left.before[0] + (left.before[1] - z.pos[1])
                        + wavelet_matrix_detail::count_bits(ml & ~left.hi);
                int b = right.before[0] + (right.before[1] - z.pos[1])
                        + wavelet_matrix_detail::count_bits(mr & ~right.hi);
                int al = (h ? l - a : a) - (i - z.pos[c]);
                int bl = (h ? r - b : b) - (j - z.pos[c]);
                ans.count += ((b - a) & h) + ((bl - al) & low);
                if constexpr (Sum) {
                    auto s = zero_sum.data() + z.base;
                    from[k] = s + a;
                    to[k] = s + b;
                    k += c >> 1;
                    auto t = zero_sum.data() + z.second + z.pos[c & 2];
                    from[k] = t + (al & low);
                    to[k] = t + (bl & low);
#if defined(__GNUC__) || defined(__clang__)
                    __builtin_prefetch(s + (a & h));
                    __builtin_prefetch(s + (b & h));
                    __builtin_prefetch(from[k]);
                    __builtin_prefetch(to[k]);
#endif
                    k += c & 1;
                }
            }
            l = i;
            r = j;
            if (l == r) break;
            row += blocks;
        }
        if (lg > height && end == height) {
            auto part = scan<Sum, Equal>(l, r, x);
            ans.count += part.count;
            if constexpr (Sum) ans.sum += part.sum;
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
        return query_impl<Sum, Equal>(l, r, x);
    }
#endif

    template<bool Sum, bool Equal = false>
    CountSum query(int l, int r, int x) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r) return {0, U()};
        if constexpr (!Equal) {
            if (x <= 0) return {0, U()};
            if (x >= (int)vals.size()) return {r - l, Sum ? U(base_sum[r] - base_sum[l]) : U()};
        }
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT() && FIRIEXP_SIMD_HAS_BMI2()) return query_bmi2<Sum, Equal>(l, r, x);
#endif
        return query_impl<Sum, Equal>(l, r, x);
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
        return Cursor(this, 0, l, r, 0, {r - l, n ? U(base_sum[r] - base_sum[l]) : U()});
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this && !cur.is_leaf());
        int d = cur.depth_, x = cur.value_index_ << 1;
        int l = cur.l_, r = cur.r_, a = l, b = r;
        CountSum low{};
        if (cur.empty()) {
            l = r = a = b = 0;
        } else if (d < height) {
            const Row &z = rows[d >> 1];
            auto row = bit.data() + (d >> 1) * blocks;
            auto &left = row[l >> 6], &right = row[r >> 6];
            Key ml = (1ULL << (l & 63)) - 1, mr = (1ULL << (r & 63)) - 1;
            auto s = zero_sum.data();
            if (!(d & 1)) {
                int i = left.before[0] + (left.before[1] - z.pos[1])
                        + wavelet_matrix_detail::popcount(ml & ~left.hi);
                int j = right.before[0] + (right.before[1] - z.pos[1])
                        + wavelet_matrix_detail::popcount(mr & ~right.hi);
                s += z.base;
                low = {j - i, U(s[j] - s[i])};
                if (d + 1 == lg) {
                    a = i;
                    b = j;
                    l += mid[d] - i;
                    r += mid[d] - j;
                }
            } else {
                int c = x & 2;
                Key h = -Key(c >> 1);
                ml &= ~(h ^ left.hi);
                mr &= ~(h ^ right.hi);
                a = left.before[c] + wavelet_matrix_detail::popcount(ml & ~left.lo);
                b = right.before[c] + wavelet_matrix_detail::popcount(mr & ~right.lo);
                l = left.before[c + 1] + wavelet_matrix_detail::popcount(ml & left.lo);
                r = right.before[c + 1] + wavelet_matrix_detail::popcount(mr & right.lo);
                s += z.second;
                low = {b - a, U(s[b] - s[a])};
            }
        } else {
            low = scan<true, true>(l, r, x, lg - d - 1);
        }
        CountSum high{cur.count() - low.count, U(cur.sum() - low.sum)};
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
        return {hi.count - lo.count, U(hi.sum - lo.sum)};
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
