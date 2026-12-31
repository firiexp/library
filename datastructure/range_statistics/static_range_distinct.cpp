#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_DISTINCT_CPP

#include "../internal/range_distinct.cpp"
#include "../../util/internal/simd.cpp"

template<class T>
class StaticRangeDistinct {
    using U = unsigned long long;
    struct Block {
        U high, low;
        unsigned pos[4], before[4];
    };
    struct Rank {
        unsigned mask = 0;
        int before = 0;

        int count(int k) const {
            return before + range_distinct_detail::popcount(mask & ((1U << (k & 31)) - 1));
        }
    };
    int n, kinds, low, high, width = 2;
    vector<U> masks;
    vector<Rank> left, right;
    vector<vector<Block>> levels;
    vector<unsigned short> last;

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    int query(int l, int r) const {
        int p = right[r >> 5].count(r), x = left[l >> 5].count(l);
        int m = n - kinds, result = r - l - p;
        if (p == m || x == m) return result + min(p, x);
        if (!p || !x) return result;
        int d = width;
        for (const auto &row : levels) {
            unsigned suffix = (4U << d) - 1;
            if (!(p & suffix)) return result + (p > x ? int(x & suffix) : 0);
            const auto &b = row[(p - 1) >> 6];
            int c = (x >> d) & 3;
            U mask = ~0ULL >> (-unsigned(p) & 63);
            U hi = -U(c >> 1), lo = -U(c & 1);
            auto eq = ~(b.high ^ hi) & mask;
            auto lt = (~b.high & hi & mask) | (eq & ~b.low & lo);
            result += int(b.before[c]) + range_distinct_detail::popcount(lt);
            p = b.pos[c] + range_distinct_detail::popcount(eq & ~(b.low ^ lo));
            d -= 2;
        }
        if (p > x / 16 * 16) result += range_distinct_detail::popcount(last[p - 1] & ((1U << (x & 15)) - 1));
        return result;
    }

#if FIRIEXP_HAS_X86_SIMD
    __attribute__((target("popcnt")))
    int query_popcnt(int l, int r) const { return query(l, r); }
#endif

    int count_repeats(int l, int r) const {
#if FIRIEXP_HAS_X86_SIMD
        if (FIRIEXP_SIMD_HAS_POPCNT()) return query_popcnt(l, r);
#endif
        return query(l, r);
    }

public:
    explicit StaticRangeDistinct(const vector<T>& values) {
        vector<int> prev;
        kinds = range_distinct_detail::previous(values, prev);
        n = values.size();
        low = high = kinds;
        if (kinds == n || kinds == 1) return;
        tie(low, high) = range_distinct_detail::gaps(prev);
        if (low == high) return;
        if (high <= 64) {
            masks = range_distinct_detail::repeat_masks(prev);
            return;
        }
        int m = n - kinds;
        left.resize(n / 32 + 1);
        right.resize(n / 32 + 1);
        int j = 0;
        for (int i = 0; i < n; ++i) {
            unsigned present = prev[i] >= 0;
            int p = max(0, prev[i]);
            left[p >> 5].mask |= present << (p & 31);
            right[i >> 5].mask |= present << (i & 31);
            prev[j] = p;
            j += present;
        }
        for (auto row : {&left, &right}) {
            int sum = 0;
            for (auto &b : *row) {
                b.before = sum;
                sum += range_distinct_detail::popcount(b.mask);
            }
        }
        prev.resize(m);
        for (int &p : prev) p = left[p >> 5].count(p);
        vector<int> next(m);
        while ((4ULL << width) < unsigned(m)) width += 2;
        for (int d = width; d >= 4; d -= 2) {
            auto &row = levels.emplace_back((m - 1) / 64 + 1);
            unsigned pos[4]{};
            int i = 0;
            for (auto &b : row) {
                unsigned base = unsigned(i) & (-4U << d);
                unsigned sum = 0;
                for (int c = 0; c < 4; ++c) {
                    unsigned start = base + (unsigned(c) << d);
                    if (base == unsigned(i)) pos[c] = start;
                    b.pos[c] = pos[c];
                    b.before[c] = sum;
                    sum += pos[c] - start;
                }
                U h = 0, l = 0;
                int len = min(64, m - i);
                for (int k = 0; k < len; ++k) {
                    int x = prev[i++], bit = (x >> d) & 3;
                    h |= U(bit >> 1) << k;
                    l |= U(bit & 1) << k;
                    next[pos[bit]++] = x;
                }
                b.high = h;
                b.low = l;
            }
            prev.swap(next);
        }
        last.resize(m);
        unsigned mask = 0;
        for (int i = 0; i < m; ++i) {
            if (!(i & 15)) mask = 0;
            mask |= 1U << (prev[i] & 15);
            last[i] = mask;
        }
    }

    int count(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        int len = r - l;
        if (len <= low) return len;
        if (len >= high) return kinds;
        if (high <= 64) return len - range_distinct_detail::popcount(masks[r] & ((1ULL << len) - 1));
        return count_repeats(l, r);
    }
};

#endif

/**
 * @brief 静的区間の種類数
 */
