#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_DYNAMIC_WEIGHTED_WAVELET_MATRIX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_DYNAMIC_WEIGHTED_WAVELET_MATRIX_CPP

#include "wavelet_matrix_common.cpp"

template <class T, class U>
struct DynamicWeightedWaveletMatrix {
    struct CountSum {
        int count;
        U sum;
    };

    class Cursor {
        friend struct DynamicWeightedWaveletMatrix;

        const DynamicWeightedWaveletMatrix *owner_;
        int depth_, l_, r_, value_index_;
        CountSum all_;

        Cursor(const DynamicWeightedWaveletMatrix *owner, int depth,
               int l, int r, int value_index, CountSum all)
            : owner_(owner), depth_(depth), l_(l), r_(r),
              value_index_(value_index), all_(all) {}

    public:
        bool is_leaf() const {
            return depth_ == owner_->lg;
        }

        bool empty() const {
            return all_.count == 0;
        }

        int count() const {
            return all_.count;
        }

        const U &sum() const {
            return all_.sum;
        }

        const CountSum &info() const {
            return all_;
        }

        typename vector<T>::const_reference value() const {
            assert(is_leaf() && !empty());
            assert(0 <= value_index_ && value_index_ < (int)owner_->vals.size());
            return owner_->vals[value_index_];
        }
    };

    struct Children {
        Cursor low;
        Cursor high;
    };

    int n, lg, blocks, slot_count;
    bool initialized, built;
    bool fixed_values;
    vector<int> mid;
    vector<int> offset;
    vector<int> current_slot;
    vector<int> slot_value_index;
    vector<U> weights;
    vector<T> vals;
    vector<T> slot_values;
    vector<pair<int, T>> value_candidates;

private:
    using Key = unsigned long long;
    vector<size_t> row_offset;
    vector<Key> bit, active;
    vector<int> pref, counts, block_mask;
    vector<U> sums, base_sum_fenwick;
    static constexpr size_t page_size = 256;
    vector<vector<U>> pages;
    vector<int> leaf_order, start, halfway;
    vector<pair<int, int>> leaf;
    int shift_ = 0;

public:
    DynamicWeightedWaveletMatrix()
        : n(0), lg(0), blocks(0), slot_count(0), initialized(false), built(false),
          fixed_values(false) {}

    explicit DynamicWeightedWaveletMatrix(int n) : DynamicWeightedWaveletMatrix() {
        init(n);
    }

    DynamicWeightedWaveletMatrix(const vector<T> &v, const vector<U> &w)
        : DynamicWeightedWaveletMatrix((int)v.size()) {
        build(v, w);
    }

    DynamicWeightedWaveletMatrix(const vector<T> &v, const vector<U> &w,
                                 const vector<pair<int, T>> &candidates)
        : DynamicWeightedWaveletMatrix((int)v.size()) {
        reserve_candidates((int)candidates.size());
        for (const auto &[k, x] : candidates) add_value_candidate(k, x);
        build(v, w);
    }

    void init(int size) {
        assert(size >= 0);
        n = size;
        lg = blocks = slot_count = 0;
        initialized = true;
        built = false;
        fixed_values = false;
        mid.clear();
        row_offset.clear();
        bit.clear();
        pref.clear();
        active.clear();
        counts.clear();
        block_mask.clear();
        sums.clear();
        pages.clear();
        base_sum_fenwick.clear();
        offset.clear();
        current_slot.clear();
        slot_value_index.clear();
        weights.clear();
        vals.clear();
        slot_values.clear();
        value_candidates.clear();
        halfway.clear();
        leaf_order.clear();
        leaf.clear();
        start.clear();
    }

    void reserve_candidates(int capacity) {
        assert(initialized && !built && capacity >= 0);
        value_candidates.reserve(capacity);
    }

    void add_value_candidate(int k, const T &x) {
        assert(initialized && !built);
        assert(0 <= k && k < n);
        value_candidates.push_back({k, x});
    }

private:
    static bool equivalent(const T &a, const T &b) {
        return !(a < b) && !(b < a);
    }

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

    static void fenwick_build(U *fw, unsigned length, unsigned mask = ~0u) {
        for (unsigned i = 1; i <= length; ++i) {
            unsigned j = i + (i & -i);
            if ((i & mask) && j <= length) fw[j] += fw[i];
        }
    }

    template<bool Sub = false>
    static void fenwick_add(U *fw, unsigned length, unsigned k, const U &x) {
        for (++k; k <= length; k += k & -k) {
            if constexpr (Sub) fw[k] = fw[k] - x;
            else fw[k] += x;
        }
    }

    template<class V>
    static V range(const V *fw, int l, int r) {
        V res{};
        for (; r > l; r &= r - 1) res += fw[r];
        for (; l > r; l &= l - 1) res = res - fw[l];
        return res;
    }

    U weight(int d, int l, int r) const {
        int base = l & ~block_mask[d];
        size_t first = row_offset[d] + base;
        l -= base;
        r -= base;
        if (pages.empty()) return range(sums.data() + first, l, r);
        return page_sum(first, l, r);
    }

    U page_sum(size_t first, int l, int r) const {
        auto get = [&](size_t i) {
            const auto &page = pages[i / page_size];
            return page.empty() ? U() : page[i % page_size];
        };
        U res{};
        for (; r > l; r &= r - 1) res += get(first + r);
        for (; l > r; l &= l - 1) res = res - get(first + l);
        return res;
    }

    int count(int d, int l, int r) const {
        if (fixed_values) return r - l;
        const Key *bits = active.data() + d * blocks;
        auto mask = [&](int p) { return bits[p >> 6] & ((1ULL << (p & 63)) - 1); };
        int a, b;
        wavelet_matrix_detail::popcount_pair(mask(l), mask(r), a, b);
        int base = d + 1 == lg ? 0 : (l >> 6) & ~(block_mask[d] >> 6);
        return b - a + range(counts.data() + d * blocks + base, (l >> 6) - base, (r >> 6) - base);
    }

    int select(int l, int k) const {
        if (fixed_values) return l + k;
        const int *fw = counts.data() + (lg - 1) * blocks;
        const Key *bits = active.data() + (lg - 1) * blocks;
        k += count(lg - 1, 0, l);
        int b = 0, step = 1;
        while (step <= (blocks - 1) / 2) step <<= 1;
        for (; step; step >>= 1) {
            int j = b + step;
            if (j < blocks && fw[j] < k) {
                k -= fw[j];
                b = j;
            }
        }
        Key mask = bits[b];
        while (--k) mask &= mask - 1;
        return b * 64 + wavelet_matrix_detail::popcount(mask ^ (mask - 1));
    }

    void toggle(int d, int pos, int delta) {
        int base = d * blocks;
        active[base + (pos >> 6)] ^= 1ULL << (pos & 63);
        int end = d + 1 == lg ? blocks - 1 : min(mid[d] >> 6, ((pos | block_mask[d]) >> 6) + 1);
        for (int j = (pos >> 6) + 1; j <= end; j += j & -j)
            counts[base + j] += delta;
    }

    int slot(int k) const {
        return fixed_values ? k : current_slot[k];
    }

    int find_slot(int k, const T &x) const {
        auto first = slot_values.begin() + offset[k];
        auto last = slot_values.begin() + offset[k + 1];
        auto it = lower_bound(first, last, x);
        if (it == last || !equivalent(*it, x)) return -1;
        return (int)(it - slot_values.begin());
    }

public:
    void build(const vector<T> &v, const vector<U> &w) {
        if (!initialized) init((int)v.size());
        assert(!built);
        assert((int)v.size() == n && (int)w.size() == n);

        assert(value_candidates.size() < size_t((~0u >> 1) - n));
        offset.assign(n + 1, 0);
        if (value_candidates.empty()) {
            slot_values = v;
            for (int i = 0; i < n; ++i) offset[i + 1] = i + 1;
        } else {
            current_slot.resize(n);
            for (const auto &item : value_candidates) ++offset[item.first + 1];
            for (int i = 0; i < n; ++i) offset[i + 1] += offset[i] + 1;
            slot_values.resize(offset[n]);
            for (int i = 0; i < n; ++i) current_slot[i] = offset[i];
            for (const auto &[k, x] : value_candidates) slot_values[current_slot[k]++] = x;
            for (int i = 0; i < n; ++i) slot_values[current_slot[i]] = v[i];
            int out = 0;
            for (int i = 0; i < n; ++i) {
                int first = offset[i], last = offset[i + 1];
                offset[i] = out;
                sort(slot_values.begin() + first, slot_values.begin() + last);
                for (int j = first; j < last; ++j) {
                    if (j != first && equivalent(slot_values[out - 1], slot_values[j])) continue;
                    if (out != j) slot_values[out] = std::move(slot_values[j]);
                    ++out;
                }
            }
            offset[n] = out;
            slot_values.resize(out);
        }
        vector<pair<int, T>>().swap(value_candidates);
        slot_count = (int)slot_values.size();

        slot_value_index.resize(slot_count);
        wavelet_matrix_detail::compress_values(slot_values, slot_value_index, vals);
        build_index();
        fixed_values = slot_count == n;
        weights = w;
        if (fixed_values) vector<int>().swap(current_slot);
        else {
            for (int i = 0; i < n; ++i) {
                current_slot[i] = find_slot(i, v[i]);
                assert(current_slot[i] != -1);
            }
        }

        lg = slot_count > 0;
        while ((1LL << lg) < (int)vals.size()) ++lg;
        blocks = (slot_count >> 6) + 1;
        mid.assign(lg, 0);
        block_mask.assign(lg, 0);
        vector<int> cur(slot_count), nxt(slot_count);
        for (int x : slot_value_index) ++cur[x];
        int k = vals.size();
        for (int d = lg - 1; d >= 0; --d) {
            for (int i = 0; i < k; i += 2) {
                mid[d] += cur[i];
                int len = cur[i];
                if (d == lg - 1 && i + 1 < k) len = max(len, cur[i + 1]);
                while (block_mask[d] < len - 1) block_mask[d] = block_mask[d] * 2 + 1;
                cur[i / 2] = cur[i] + (i + 1 < k ? cur[i + 1] : 0);
            }
            k = (k + 1) / 2;
        }
        bit.assign(lg * blocks, 0);
        pref.assign(lg * blocks, 0);
        row_offset.resize(lg);
        size_t size = 0;
        for (int d = 0; d < lg; ++d) {
            row_offset[d] = size;
            int length = d + 1 == lg ? slot_count : mid[d];
            assert(size_t(length) + 1 <= sums.max_size() - size);
            size += length + 1;
        }
        vector<char> enabled;
        vector<U> slot_weight;
        bool all_zero = false;
        if constexpr (is_integral_v<U>) {
            all_zero = all_of(w.begin(), w.end(), [](U x) { return x == 0; });
        }
        if (all_zero && size >= page_size) pages.resize((size - 1) / page_size + 1);
        else sums.assign(size, U());
        if (!fixed_values) {
            active.assign(lg * blocks, 0);
            counts.assign(lg * blocks, 0);
            enabled.resize(slot_count);
            if (!all_zero) slot_weight.resize(slot_count);
            for (int i = 0; i < n; ++i) {
                enabled[current_slot[i]] = 1;
                if (!all_zero) slot_weight[current_slot[i]] = w[i];
            }
        }
        const auto &active_weight = fixed_values ? w : slot_weight;
        for (int i = 0; i < slot_count; ++i) cur[i] = i;
        for (int d = 0; d < lg; ++d) {
            int pos[2] = {0, mid[d]};
            for (int i = 0; i < blocks; ++i) {
                int base = d * blocks + i;
                pref[base] = pos[1] - mid[d];
                Key mask = 0;
                int last = i * 64 + min(64, slot_count - i * 64);
                for (int j = i * 64; j < last; ++j) {
                    int id = cur[j];
                    int b = (slot_value_index[id] >> (lg - 1 - d)) & 1;
                    mask |= Key(b) << (j & 63);
                    nxt[pos[b]++] = id;
                }
                bit[base] = mask;
            }
            cur.swap(nxt);
            if (d + 1 == lg / 2) {
                halfway.resize(slot_count);
                for (int i = 0; i < slot_count; ++i) halfway[cur[i]] = i;
            }
            int length = d + 1 == lg ? slot_count : mid[d];
            if (!fixed_values) {
                for (int i = 0; i < length;) {
                    int base = d * blocks + i / 64;
                    int last = i + min(64, length - i);
                    Key mask = 0;
                    for (; i < last; ++i) mask |= Key(enabled[cur[i]]) << (i & 63);
                    active[base] = mask;
                    if (i % 64 == 0) counts[base + 1] = wavelet_matrix_detail::popcount(mask);
                }
                int *fw = counts.data() + d * blocks;
                for (int i = 1; i < blocks; ++i) {
                    int j = i + (i & -i);
                    if ((d + 1 == lg || (i & (block_mask[d] >> 6))) && j < blocks) fw[j] += fw[i];
                }
            }
            if (!all_zero) {
                U *fw = sums.data() + row_offset[d];
                for (int i = 0; i < length; ++i) fw[i + 1] = active_weight[cur[i]];
                fenwick_build(fw, length, block_mask[d]);
            }
        }
        if (lg > 8) {
            leaf_order.swap(cur);
            leaf.resize(vals.size());
            for (int i = 0; i < slot_count; ++i) {
                int x = slot_value_index[leaf_order[i]];
                if (i == 0 || x != slot_value_index[leaf_order[i - 1]]) leaf[x].first = i;
                leaf[x].second = i + 1;
            }
        }
        base_sum_fenwick.assign(n + 1, U());
        for (int i = 0; i < n; ++i) base_sum_fenwick[i + 1] = w[i];
        fenwick_build(base_sum_fenwick.data(), n);
        built = true;
    }

private:
    template<int Delta, bool Sub = (Delta < 0)>
    void add_slot(int p, const U &x) {
        bool add = true;
        if constexpr (is_integral_v<U>) add = x != 0;
        bool direct = pages.empty();
        int path[sizeof(unsigned) * 8];
        unsigned index = slot_value_index[p];
        int h = lg / 2, q = h ? halfway[p] : p;
        auto move_to = [&](int d, int i, int hi) {
            int lo = i - hi;
#if defined(__GNUC__) || defined(__clang__)
            if (direct && add) __builtin_prefetch(sums.data() + row_offset[d] + lo, 1);
#endif
            return (index >> (lg - 1 - d) & 1) ? mid[d] + hi : lo;
        };
        for (int d = 0; d < h; ++d) {
            int a = d * blocks + (p >> 6), b = (d + h) * blocks + (q >> 6);
            int x1, x2;
            wavelet_matrix_detail::popcount_pair(bit[a] & ((1ULL << (p & 63)) - 1),
                                                  bit[b] & ((1ULL << (q & 63)) - 1), x1, x2);
            p = path[d] = move_to(d, p, pref[a] + x1);
            q = path[d + h] = move_to(d + h, q, pref[b] + x2);
        }
        if (lg & 1) {
            int base = (lg - 1) * blocks + (q >> 6);
            int hi = pref[base] + wavelet_matrix_detail::popcount(bit[base] & ((1ULL << (q & 63)) - 1));
            path[lg - 1] = move_to(lg - 1, q, hi);
        }
        unsigned mask = (~index & ((1u << lg) - 1)) | 1;
        while (mask) {
#if defined(__GNUC__) || defined(__clang__)
            int shift = __builtin_ctz(mask);
#else
            int shift = 0;
            while (!(mask >> shift & 1)) ++shift;
#endif
            int d = lg - 1 - shift;
            p = path[d];
            if constexpr (Delta != 0) toggle(d, p, Delta);
            if (add) {
                unsigned len = d + 1 == lg ? slot_count : mid[d];
                len = min(len, (p | block_mask[d]) + 1u);
                if (direct) {
                    fenwick_add<Sub>(sums.data() + row_offset[d], len, p, x);
                } else {
                    for (unsigned i = p + 1; i <= len; i += i & -i) {
                        size_t j = row_offset[d] + i;
                        auto &page = pages[j / page_size];
                        if (page.empty()) page.resize(page_size);
                        U &a = page[j % page_size];
                        if constexpr (Sub) a = a - x;
                        else a += x;
                    }
                }
            }
            mask &= mask - 1;
        }
    }

    static bool difference(const U &w, const U &old, U &delta) {
        if constexpr ((is_integral_v<U> && is_signed_v<U>)
#if defined(__SIZEOF_INT128__)
                      || is_same_v<U, __int128_t>
#endif
        ) {
#if defined(__GNUC__) || defined(__clang__)
            return !__builtin_sub_overflow(w, old, &delta);
#else
            if ((w < 0) != (old < 0)) return false;
#endif
        }
        delta = w - old;
        return true;
    }

    void replace_weight(int k, const U &w, bool same_slot) {
        const U &old = weights[k];
        U delta;
        if (difference(w, old, delta)) {
            fenwick_add(base_sum_fenwick.data(), n, k, delta);
            if (same_slot) add_slot<0>(slot(k), delta);
        } else {
            fenwick_add<true>(base_sum_fenwick.data(), n, k, old);
            fenwick_add(base_sum_fenwick.data(), n, k, w);
            if (same_slot) {
                add_slot<0, true>(slot(k), old);
                add_slot<0>(slot(k), w);
            }
        }
    }

public:
    bool set_value(int k, const T &x) {
        assert(built && 0 <= k && k < n);
        int next_slot = find_slot(k, x);
        if (next_slot == -1) return false;
        int old_slot = slot(k);
        if (old_slot == next_slot) return true;
        add_slot<-1>(old_slot, weights[k]);
        add_slot<1>(next_slot, weights[k]);
        current_slot[k] = next_slot;
        return true;
    }

    void set_weight(int k, const U &w) {
        assert(built && 0 <= k && k < n);
        replace_weight(k, w, true);
        weights[k] = w;
    }

    void add_weight(int k, const U &delta) {
        assert(built && 0 <= k && k < n);
        fenwick_add(base_sum_fenwick.data(), n, k, delta);
        add_slot<0>(slot(k), delta);
        weights[k] += delta;
    }

    bool set(int k, const T &x, const U &w) {
        assert(built && 0 <= k && k < n);
        int next_slot = find_slot(k, x);
        if (next_slot == -1) return false;
        int old_slot = slot(k);
        if (old_slot == next_slot) {
            set_weight(k, w);
            return true;
        }
        replace_weight(k, w, false);
        add_slot<-1>(old_slot, weights[k]);
        add_slot<1>(next_slot, w);
        current_slot[k] = next_slot;
        weights[k] = w;
        return true;
    }

    typename vector<T>::const_reference get_value(int k) const {
        assert(built && 0 <= k && k < n);
        return slot_values[slot(k)];
    }

    const U &get_weight(int k) const {
        assert(built && 0 <= k && k < n);
        return weights[k];
    }

private:
    void rank(int d, int l, int r, int &a, int &b) const {
        wavelet_matrix_detail::rank1_pair<true, true>(
                bit.data() + d * blocks, pref.data() + d * blocks, l, r, a, b);
    }

    template<bool Count, bool Sum>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    void descend(int d, int &l, int &r, int xi, CountSum &res) const {
        int a, b;
        rank(d, l, r, a, b);
        l -= a;
        r -= b;
        if ((xi >> (lg - 1 - d)) & 1) {
            if constexpr (Count) res.count += count(d, l, r);
            if constexpr (Sum) {
                if (l < r) res.sum += weight(d, l, r);
            }
            l = mid[d] + a;
            r = mid[d] + b;
        }
    }

    template<bool Count, bool Sum>
    CountSum less(int l, int r, int xi) const {
        assert(built && 0 <= l && l <= r && r <= n);
        CountSum res{0, U()};
        if (xi <= 0 || l == r) return res;
        if (xi >= (int)vals.size()) {
            if constexpr (Count) res.count = r - l;
            if constexpr (Sum) res.sum = range(base_sum_fenwick.data(), l, r);
        } else {
            l = offset[l];
            r = offset[r];
            for (int d = 0; d < lg; ++d) descend<Count, Sum>(d, l, r, xi, res);
        }
        return res;
    }

public:
    CountSum count_sum_less_index(int l, int r, int xi) const {
        return less<true, true>(l, r, xi);
    }

    CountSum count_sum_less(int l, int r, const T &x) const {
        return count_sum_less_index(l, r, bound(x));
    }

    CountSum count_sum_less_equal(int l, int r, const T &x) const {
        return count_sum_less_index(l, r, bound<true>(x));
    }

    int count_less(int l, int r, const T &x) const {
        return less<true, false>(l, r, bound(x)).count;
    }

    int count_less_equal(int l, int r, const T &x) const {
        return less<true, false>(l, r, bound<true>(x)).count;
    }

    U sum_less(int l, int r, const T &x) const {
        return less<false, true>(l, r, bound(x)).sum;
    }

    U sum_less_equal(int l, int r, const T &x) const {
        return less<false, true>(l, r, bound<true>(x)).sum;
    }

private:
    template<bool Count, bool Sum>
    CountSum interval(int l, int r, const T &lower, const T &upper) const {
        assert(built && 0 <= l && l <= n && 0 <= r && r <= n);
        if (l >= r || !(lower < upper)) return {0, U()};
        int lo = bound(lower), hi = bound(upper);
        if (lo == hi) return {0, U()};
        CountSum x{0, U()}, y{0, U()};
        if (!lo || hi == int(vals.size())) {
            x = less<Count, Sum>(l, r, lo);
            y = less<Count, Sum>(l, r, hi);
        } else {
            int a = offset[l], b = offset[r], i = a, j = b;
            for (int d = 0; d < lg; ++d) {
                descend<Count, Sum>(d, a, b, lo, x);
                descend<Count, Sum>(d, i, j, hi, y);
            }
        }
        if constexpr (Count) y.count -= x.count;
        if constexpr (Sum) y.sum = y.sum - x.sum;
        return y;
    }

public:
    Cursor range_cursor(int l, int r) const {
        assert(built && 0 <= l && l <= r && r <= n);
        return Cursor(this, 0, offset[l], offset[r], 0,
                      {r - l, range(base_sum_fenwick.data(), l, r)});
    }

    Children split(const Cursor &cur) const {
        assert(cur.owner_ == this);
        assert(!cur.is_leaf());

        int l1, r1;
        rank(cur.depth_, cur.l_, cur.r_, l1, r1);
        int l0 = cur.l_ - l1;
        int r0 = cur.r_ - r1;

        CountSum low{count(cur.depth_, l0, r0), weight(cur.depth_, l0, r0)};
        CountSum high{
                cur.all_.count - low.count,
                U(cur.all_.sum - low.sum)
        };

        int next_depth = cur.depth_ + 1;
        int prefix = cur.value_index_ << 1;
        return {
                Cursor(this, next_depth, l0, r0, prefix, low),
                Cursor(this, next_depth,
                       mid[cur.depth_] + l1, mid[cur.depth_] + r1,
                       prefix | 1, high)
        };
    }

private:
    template<bool Sum>
    auto quantile(int l, int r, int k) const {
        l = offset[l];
        r = offset[r];
        int xi = 0;
        U res{};
        for (int d = 0; d < lg; ++d) {
            int a, b;
            rank(d, l, r, a, b);
            int m = count(d, l - a, r - b);
            if (!Sum && lg > 8) {
                bool hi = k >= m;
                int p = l - a, q = r - b;
                l = p + hi * (mid[d] + a - p);
                r = q + hi * (mid[d] + b - q);
                k -= m * hi;
                xi = xi * 2 + hi;
                continue;
            }
            if constexpr (!Sum) xi <<= 1;
            if (k < m) {
                l -= a;
                r -= b;
            } else {
                k -= m;
                if constexpr (Sum) {
                    res += weight(d, l - a, r - b);
                    if (!k) return res;
                } else ++xi;
                l = mid[d] + a;
                r = mid[d] + b;
            }
        }
        if constexpr (Sum) return U(res + weight(lg - 1, l, select(l, k)));
        else return T(vals[xi]);
    }

public:
    T kth_smallest(int l, int r, int k) const {
        assert(built && 0 <= l && l <= r && r <= n && 0 <= k && k < r - l);
        return quantile<false>(l, r, k);
    }

    T kth_largest(int l, int r, int k) const {
        assert(built && 0 <= l && l <= r && r <= n && 0 <= k && k < r - l);
        return quantile<false>(l, r, r - l - 1 - k);
    }

    U sum_k_smallest(int l, int r, int k) const {
        assert(built && 0 <= l && l <= r && r <= n && 0 <= k && k <= r - l);
        if (!k) return U();
        if (k == r - l) return range(base_sum_fenwick.data(), l, r);
        return quantile<true>(l, r, k);
    }

private:
    template<bool Count, bool Sum>
    CountSum equal_at(int l, int r, const T &x) const {
        assert(built && 0 <= l && l <= r && r <= n);
        if (r - l <= 4) {
            CountSum res{0, U()};
            for (int i = l; i < r; ++i) if (equivalent(get_value(i), x)) {
                if constexpr (Count) ++res.count;
                if constexpr (Sum) res.sum += weights[i];
            }
            return res;
        }
        int xi = bound(x);
        if (xi == (int)vals.size() || !equivalent(vals[xi], x)) return {0, U()};
        l = offset[l];
        r = offset[r];
        if (leaf.empty() || leaf[xi].second - leaf[xi].first > (int)vals.size()) {
            for (int d = 0; d < lg; ++d) {
                int l1, r1;
                rank(d, l, r, l1, r1);
                if (xi >> (lg - 1 - d) & 1) {
                    l = mid[d] + l1;
                    r = mid[d] + r1;
                } else {
                    l -= l1;
                    r -= r1;
                }
            }
        } else {
            auto [a, b] = leaf[xi];
            auto first = leaf_order.begin() + a;
            auto last = leaf_order.begin() + b;
            l = lower_bound(first, last, l) - leaf_order.begin();
            r = lower_bound(leaf_order.begin() + l, last, r) - leaf_order.begin();
        }
        CountSum res{0, U()};
        if constexpr (Count) res.count = count(lg - 1, l, r);
        if constexpr (Sum) res.sum = weight(lg - 1, l, r);
        return res;
    }

public:
    CountSum count_sum_equal(int l, int r, const T &x) const {
        return equal_at<true, true>(l, r, x);
    }

    int freq(int l, int r, const T &x) const {
        return equal_at<true, false>(l, r, x).count;
    }

    U sum_equal(int l, int r, const T &x) const {
        return equal_at<false, true>(l, r, x).sum;
    }

    CountSum range_count_sum(int l, int r, const T &lower, const T &upper) const {
        return interval<true, true>(l, r, lower, upper);
    }

    bool prev_value(int l, int r, const T &upper, T &res) const {
        assert(built && 0 <= l && l <= n && 0 <= r && r <= n);
        if (l >= r) return false;
        int k = count_less(l, r, upper);
        if (!k) return false;
        res = kth_smallest(l, r, k - 1);
        return true;
    }

    bool next_value(int l, int r, const T &lower, T &res) const {
        assert(built && 0 <= l && l <= n && 0 <= r && r <= n);
        if (l >= r) return false;
        int k = count_less(l, r, lower);
        if (k == r - l) return false;
        res = kth_smallest(l, r, k);
        return true;
    }

    int range_freq(int l, int r, const T &lower, const T &upper) const {
        return interval<true, false>(l, r, lower, upper).count;
    }

    U range_sum(int l, int r, const T &lower, const T &upper) const {
        return interval<false, true>(l, r, lower, upper).sum;
    }
};

#endif

/**
 * @brief 動的重み付きWavelet Matrix(Dynamic Weighted Wavelet Matrix)
 */
