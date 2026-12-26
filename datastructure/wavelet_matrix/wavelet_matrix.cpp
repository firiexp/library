#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_CPP

#include "wavelet_matrix_common.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

template <class T>
struct WaveletMatrix {
    class Cursor {
        friend struct WaveletMatrix;

        const WaveletMatrix *owner_;
        int depth_, l_, r_, value_index_, size_;
        unsigned left_sum_;

        Cursor(const WaveletMatrix *owner, int depth, int l, int r, int value_index,
               int size, unsigned left_sum = 0)
            : owner_(owner), depth_(depth), l_(l), r_(r), value_index_(value_index),
              size_(size), left_sum_(left_sum) {}

    public:
        int count() const { return size_; }
        bool empty() const { return !size_; }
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
    vector<T> vals;

    WaveletMatrix() : n(0), lg(0), blocks(0) {}
    explicit WaveletMatrix(const vector<T> &v) { build(v); }

private:
    using Key = unsigned long long;
    vector<int> start;
    int shift_ = 0;

    void build_index() {
        start.clear();
        if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
            int m = vals.size();
            if (m < 2) return;
            Key base = vals[0], span = Key(vals.back()) - base;
            shift_ = 0;
            if (span == vals.size() - 1) return;
            while ((span >> shift_) > vals.size() / 8 + 4) ++shift_;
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
            }
        }
        if constexpr (Upper) return upper_bound(a, b, x) - vals.begin();
        else return lower_bound(a, b, x) - vals.begin();
    }

    struct Block {
        Key high, low;
        unsigned before[4];
    };

    vector<Block> bit;
    vector<Key> masks;
    vector<int> ordered;
    int words = 0;
    vector<unsigned> offset_sum;
    int candidate = 0, max_count = 0, other_count = 0;

    void build_masks(const vector<int> &cur, int *pos) {
        masks.assign(words ? (n + 1) * words : 0, 0);
        ordered.resize(words ? n : 0);
        if (!words) return;
        int m = vals.size();
        fill_n(pos, m, 0);
        for (int x : cur) ++pos[x];
        for (int i = 1; i < m; ++i) pos[i] += pos[i - 1];
        for (int i = 0; i < n; ++i) {
            int j = --pos[cur[i]];
            ordered[j] = cur[i];
            masks[(i + 1) * words + (j >> 6)] = 1ULL << (j & 63);
        }
        for (int i = words; i < (int)masks.size(); ++i) masks[i] |= masks[i - words];
    }

#if FIRIEXP_HAS_X86_SIMD
    struct Permutation {
        alignas(32) int take[256][8]{}, mask[9][8]{};

        Permutation() {
            for (int m = 0; m < 256; ++m) {
                int j = 0;
                for (int k = 0; k < 8; ++k) if (m >> k & 1) take[m][j++] = k;
            }
            for (int i = 1; i <= 8; ++i) fill_n(mask[i], i, -1);
        }
    };

    __attribute__((target("avx2,popcnt")))
    int scatter8(const int *v, int shift, Block *row, int *next, int *pos) const {
        static const Permutation table;
        auto high = _mm_cvtsi32_si128(31 - shift);
        auto low = _mm_cvtsi32_si128(32 - shift);
        int i = 0;
        for (; i <= n - 64; i += 64) {
            auto &b = row[i >> 6];
            copy_n(pos, 4, b.before);
            Key h = 0, l = 0;
            for (int j = 0; j < 64; j += 8) {
                auto x = _mm256_loadu_si256((const __m256i *)(v + i + j));
                int hi = _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(x, high)));
                int lo = _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(x, low)));
                h |= Key(hi) << j;
                l |= Key(lo) << j;
                int masks[4] = {255 ^ (hi | lo), ~hi & lo, hi & ~lo, hi & lo};
                for (int c = 0; c < 4; ++c) {
                    int m = masks[c];
                    if (!m) continue;
                    int k = __builtin_popcount(m);
                    auto order = _mm256_load_si256((const __m256i *)table.take[m]);
                    auto mask = _mm256_load_si256((const __m256i *)table.mask[k]);
                    auto y = _mm256_permutevar8x32_epi32(x, order);
                    _mm256_maskstore_epi32(next + pos[c], mask, y);
                    pos[c] += k;
                }
            }
            b.high = h;
            b.low = l;
        }
        return i;
    }

    __attribute__((target("avx512f,popcnt")))
    int scatter(const int *v, int shift, Block *row, int *next, int *pos) const {
        auto high = _mm512_set1_epi32(1 << shift);
        auto low = _mm512_set1_epi32((1 << shift) >> 1);
        int i = 0;
        for (; i <= n - 64; i += 64) {
            auto &b = row[i >> 6];
            copy_n(pos, 4, b.before);
            Key h = 0, l = 0;
            for (int j = 0; j < 64; j += 16) {
                auto x = _mm512_loadu_si512(v + i + j);
                auto hi = _mm512_test_epi32_mask(x, high);
                auto lo = _mm512_test_epi32_mask(x, low);
                h |= Key(hi) << j;
                l |= Key(lo) << j;
                __mmask16 a0 = ~(hi | lo), a1 = ~hi & lo, a2 = hi & ~lo, a3 = hi & lo;
                _mm512_mask_compressstoreu_epi32(next + pos[0], a0, x);
                _mm512_mask_compressstoreu_epi32(next + pos[1], a1, x);
                _mm512_mask_compressstoreu_epi32(next + pos[2], a2, x);
                _mm512_mask_compressstoreu_epi32(next + pos[3], a3, x);
                pos[0] += __builtin_popcount(a0);
                pos[1] += __builtin_popcount(a1);
                pos[2] += __builtin_popcount(a2);
                pos[3] += __builtin_popcount(a3);
            }
            b.high = h;
            b.low = l;
        }
        return i;
    }
#endif

    void histogram(const vector<int> &cur, int freq[][4]) {
        constexpr int width = 12;
        int cnt[1 << width];
        unsigned index = 0;
        max_count = n;
        other_count = 0;
        int pad = lg & 1;
        for (int shift = 0, d = (lg + 1) / 2; shift < lg; shift += width) {
            int bins = 1 << min(width, lg + pad - shift);
            fill_n(cnt, bins, 0);
            for (unsigned x : cur) ++cnt[(x << pad >> shift) & (bins - 1)];
            int best = 0, top = 0, next = 0;
            for (int i = 0; i < bins; ++i) {
                if (cnt[i] > top) {
                    next = top;
                    top = cnt[i];
                    best = i;
                } else next = max(next, cnt[i]);
            }
            max_count = min(max_count, top);
            other_count = max(other_count, next);
            index |= unsigned(best) << shift;
            for (; bins > 1; bins /= 4) {
                int *f = freq[--d];
                for (int i = 0; i < bins; i += 4) {
                    for (int c = 0; c < 4; ++c) f[c] += cnt[i + c];
                    cnt[i / 4] = cnt[i] + cnt[i + 1] + cnt[i + 2] + cnt[i + 3];
                }
            }
        }
        candidate = index >> pad;
        words = (n >> 6) + ((n & 63) != 0);
        if (lg > width || max_count == n || words > (lg + 1) / 2) words = 0;
        build_masks(cur, cnt);
    }

public:
    void build_from_index_internal(vector<int> cur) {
        assert(max(cur.size(), vals.size()) < size_t(numeric_limits<int>::max()));
        n = cur.size();
        int m = vals.size();
        assert(all_of(cur.begin(), cur.end(), [m](int x) { return 0 <= x && x < m; }));
        assert(adjacent_find(vals.begin(), vals.end(),
                             [](const T &a, const T &b) { return !(a < b); }) == vals.end());
        build_index();
        lg = n > 0;
        while (n && (1LL << lg) < m) ++lg;
        blocks = (n >> 6) + 1;
        bit.assign(((lg + 1) / 2) * blocks, Block{});
        offset_sum.resize((lg + 1) / 2);
        int freq[16][4]{};
        histogram(cur, freq);
        vector<int> nxt(n);
        for (int d = 0; d < lg; d += 2) {
            int *count = freq[d / 2];
            int pos[4]{};
            for (int c = 1; c < 4; ++c) pos[c] = pos[c - 1] + count[c - 1];
            offset_sum[d / 2] = unsigned(pos[1]) + pos[2] + pos[3];
            auto row = bit.data() + d / 2 * blocks;
            int i = 0, shift = lg - 1 - d;
#if FIRIEXP_HAS_X86_SIMD
            if (FIRIEXP_SIMD_HAS_AVX512F() && FIRIEXP_SIMD_HAS_POPCNT())
                i = scatter(cur.data(), shift, row, nxt.data(), pos);
            else if (FIRIEXP_SIMD_HAS_AVX2() && FIRIEXP_SIMD_HAS_POPCNT())
                i = scatter8(cur.data(), shift, row, nxt.data(), pos);
#endif
            for (int j = i >> 6; j < blocks; ++j) {
                auto &b = row[j];
                copy_n(pos, 4, b.before);
                Key h = 0, l = 0;
                int len = min(n - i, 64);
                for (int k = 0; k < len; ++k) {
                    int x = cur[i + k];
                    int c = (unsigned(x) << 1) >> shift & 3;
                    h |= Key(c >> 1) << k;
                    l |= Key(c & 1) << k;
                    nxt[pos[c]++] = x;
                }
                b.high = h;
                b.low = l;
                i += len;
            }
            cur.swap(nxt);
        }
    }

    void build(const vector<T> &v) {
        vector<int> cur(v.size());
        wavelet_matrix_detail::compress_values(v, cur, vals);
        build_from_index_internal(std::move(cur));
    }

    void build_from_index(const vector<int> &idx, const vector<T> &sorted_vals) {
        vals = sorted_vals;
        build_from_index_internal(idx);
    }

private:
    static int rank(const Block &b, int i, int c) {
        Key high = b.high ^ Key((c >> 1) - 1);
        Key low = b.low ^ Key((c & 1) - 1);
        return b.before[c] + wavelet_matrix_detail::count_bits((high & low) & ((1ULL << (i & 63)) - 1));
    }

    static unsigned zeros(const Block &b, int i) {
        return b.before[0] + b.before[1] + wavelet_matrix_detail::count_bits(~b.high & ((1ULL << (i & 63)) - 1));
    }

    template<bool Equal>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    int count_impl(int l, int r, int x) const {
        int res = 0;
        auto row = bit.data();
        for (int d = 0; d < lg; d += 2, row += blocks) {
            int c = (unsigned(x) << 1) >> (lg - d - 1) & 3;
            const Block &a = row[l >> 6], &b = row[r >> 6];
            int i = rank(a, l, c), j = rank(b, r, c);
            if constexpr (!Equal) {
                if (c == 1) res += rank(b, r, 0) - rank(a, l, 0);
                if (c == 2) res += zeros(b, r) - zeros(a, l);
                if (c == 3) res += (r - l) - (j - i);
            }
            l = i;
            r = j;
            if (l == r) break;
        }
        return Equal ? r - l : res;
    }

#if FIRIEXP_HAS_X86_SIMD
    template<bool Equal>
    __attribute__((target("popcnt,bmi2")))
    int count_bmi2(int l, int r, int x) const {
        return count_impl<Equal>(l, r, x);
    }
#endif

    template<bool Equal>
    int count_index(int l, int r, int x) const {
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT() && FIRIEXP_SIMD_HAS_BMI2()) return count_bmi2<Equal>(l, r, x);
#endif
        return count_impl<Equal>(l, r, x);
    }

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    __attribute__((target("bmi2")))
    static int select_bit(Key x, int k) {
        return __builtin_ctzll(_pdep_u64(1ULL << k, x));
    }
#endif

    template<bool Bmi2>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    int kth_mask(int l, int r, int k) const {
        auto a = masks.data() + l * words, b = masks.data() + r * words;
        for (int i = 0; ; ++i) {
            assert(i < words);
            Key x = a[i] ^ b[i];
            int count = wavelet_matrix_detail::count_bits(x);
            if (k < count) {
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
                if constexpr (Bmi2) return ordered[i * 64 + select_bit(x, k)];
#endif
                while (k--) x &= x - 1;
                return ordered[i * 64 + wavelet_matrix_detail::count_bits((x & -x) - 1)];
            }
            k -= count;
        }
    }

    template<bool WithCount, bool Bmi2 = false>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    auto kth_smallest_index_impl(int l, int r, int k) const {
        if constexpr (!WithCount) {
            if (words) return kth_mask<Bmi2>(l, r, k);
        }
        auto row = bit.data();
        unsigned idx = 0;
        for (int d = 0; d < lg; d += 2, row += blocks) {
            const Block &a = row[l >> 6], &b = row[r >> 6];
            int mid = zeros(b, r) - zeros(a, l);
            int hi = k >= mid;
            k -= mid & -hi;
            int count = rank(b, r, hi * 2) - rank(a, l, hi * 2);
            int lo = k >= count;
            k -= count & -lo;
            int c = 2 * hi + lo;
            idx = idx << 2 | c;
            if (!WithCount && d + 2 >= lg) break;
            l = rank(a, l, c);
            r = rank(b, r, c);
        }
        int index = idx >> (lg & 1);
        if constexpr (WithCount) return pair<int, int>{index, r - l};
        else return index;
    }

#if FIRIEXP_HAS_X86_SIMD
    template<bool WithCount>
    __attribute__((target("popcnt,bmi2")))
    auto kth_smallest_index_bmi2(int l, int r, int k) const {
        return kth_smallest_index_impl<WithCount, true>(l, r, k);
    }
#endif

    template<bool WithCount>
    auto kth_smallest_index(int l, int r, int k) const {
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT() && FIRIEXP_SIMD_HAS_BMI2()) {
            return kth_smallest_index_bmi2<WithCount>(l, r, k);
        }
#endif
        return kth_smallest_index_impl<WithCount>(l, r, k);
    }

public:
    Cursor range_cursor(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        return Cursor(this, 0, l, r, 0, r - l);
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this && !cur.is_leaf());
        int l = cur.l_, r = cur.r_, d = cur.depth_, x = cur.value_index_;
        auto row = bit.data() + (d / 2) * blocks;
        const auto &a = row[l >> 6], &b = row[r >> 6];
        int depth = d + 1, idx = x << 1;
        int p, q;
        Key left = (1ULL << (l & 63)) - 1;
        Key right = (1ULL << (r & 63)) - 1;
        if (!(d & 1)) {
            wavelet_matrix_detail::popcount_pair(~a.high & left, ~b.high & right, p, q);
            unsigned u = a.before[0] + a.before[1] + p, v = b.before[0] + b.before[1] + q;
            int z = v - u;
            return {Cursor(this, depth, l, r, idx, z, u),
                    Cursor(this, depth, l, r, idx + 1, cur.size_ - z, offset_sum[d / 2] + l - u)};
        }
        int c = (x & 1) * 2;
        Key mask = Key(x & 1) - 1;
        wavelet_matrix_detail::popcount_pair((a.high ^ mask) & ~a.low & left,
                                            (b.high ^ mask) & ~b.low & right, p, q);
        int a0 = a.before[c] + p, b0 = b.before[c] + q;
        int a1 = cur.left_sum_ - a0, b1 = cur.left_sum_ + cur.size_ - b0;
        return {Cursor(this, depth, a0, b0, idx, b0 - a0),
                Cursor(this, depth, a1, b1, idx + 1, b1 - a1)};
    }

    int count_less_index(int l, int r, int xi) const {
        assert(0 <= l && l <= r && r <= n);
        if (xi <= 0 || l >= r || n == 0) return 0;
        if (xi >= (int)vals.size()) return r - l;
        return count_index<false>(l, r, xi);
    }

    int count_less(int l, int r, const T &x) const {
        return count_less_index(l, r, bound(x));
    }

    int count_less_equal(int l, int r, const T &x) const {
        return count_less_index(l, r, bound<true>(x));
    }

    int count_equal_index(int l, int r, int xi) const {
        assert(0 <= l && l <= r && r <= n);
        if (l >= r || n == 0 || xi < 0 || xi >= (int)vals.size()) return 0;
        return count_index<true>(l, r, xi);
    }

    vector<pair<int, int>> top_k_freq_index(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= n);
        if (k <= 0 || l >= r) return {};
        vector<pair<int, int>> best;
        best.reserve(min({k, r - l, (int)vals.size()}));
        auto better = [](const auto &a, const auto &b) {
            return a.first != b.first ? a.first > b.first : a.second < b.second;
        };
        auto dfs = [&](auto &self, Cursor cur) -> void {
            int count = cur.count();
            if (count == 0 || ((int)best.size() == k && count <= best.front().first)) return;
            if (!cur.is_leaf()) {
                auto ch = split(cur);
                self(self, ch.low);
                self(self, ch.high);
            } else {
                if ((int)best.size() == k) {
                    pop_heap(best.begin(), best.end(), better);
                    best.pop_back();
                }
                best.emplace_back(count, cur.value_index_);
                push_heap(best.begin(), best.end(), better);
            }
        };
        dfs(dfs, range_cursor(l, r));
        sort_heap(best.begin(), best.end(), better);
        return best;
    }

    vector<pair<int, T>> top_k_freq(int l, int r, int k) const {
        auto idx_res = top_k_freq_index(l, r, k);
        vector<pair<int, T>> res;
        res.reserve(idx_res.size());
        for (const auto &p : idx_res) res.push_back({p.first, vals[p.second]});
        return res;
    }

    int range_freq(int l, int r, const T &lower, const T &upper) const {
        assert(0 <= l && l <= r && r <= n);
        if (!(lower < upper) || l >= r) return 0;
        return count_less(l, r, upper) - count_less(l, r, lower);
    }

    int freq(int l, int r, const T &x) const {
        assert(0 <= l && l <= r && r <= n);
        int xi = bound(x);
        if (xi == (int)vals.size() || x < vals[xi]) return 0;
        return count_equal_index(l, r, xi);
    }

    T kth_smallest(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= n && 0 <= k && k < r - l);
        if (max_count == n) return vals[candidate];
        return vals[kth_smallest_index<false>(l, r, k)];
    }

    T kth_largest(int l, int r, int k) const {
        assert(0 <= l && l <= r && r <= n && 0 <= k && k < r - l);
        return kth_smallest(l, r, r - l - 1 - k);
    }

    bool majority(int l, int r, T &res) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return false;
        int half = (r - l) / 2;
        if (max_count <= half) return false;
        if (other_count <= half) {
            if (count_equal_index(l, r, candidate) <= half) return false;
            res = vals[candidate];
            return true;
        }
        auto [idx, count] = kth_smallest_index<true>(l, r, half);
        if (count <= half) return false;
        res = vals[idx];
        return true;
    }

    bool prev_value(int l, int r, const T &upper, T &res) const {
        int k = count_less(l, r, upper);
        if (!k) return false;
        res = kth_smallest(l, r, k - 1);
        return true;
    }

    bool next_value(int l, int r, const T &lower, T &res) const {
        int k = count_less(l, r, lower);
        if (k >= r - l) return false;
        res = kth_smallest(l, r, k);
        return true;
    }
};

/**
 * @brief Wavelet Matrix
 */

#endif
