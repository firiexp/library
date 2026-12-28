#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_DYNAMIC_BITSET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_BITSET_DYNAMIC_BITSET_CPP

#include "bitset_count.cpp"
#include "internal/bitset_shift.cpp"

namespace dynamic_bitset_detail {
using Word = unsigned long long;
inline constexpr int avx2_threshold_words = 8;

inline constexpr int word_count(int n) {
    assert(n >= 0);
    return (n + 63LL) / 64;
}

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
template<char Op>
__attribute__((target("avx2"))) inline void combine(Word *dst, const Word *src, int m) {
    int i = 0;
#pragma GCC unroll 2
    for (; i + 4 <= m; i += 4) {
        auto x = _mm256_loadu_si256((const __m256i *)(dst + i));
        auto y = _mm256_loadu_si256((const __m256i *)(src + i));
        if constexpr (Op == '&') x = _mm256_and_si256(x, y);
        if constexpr (Op == '|') x = _mm256_or_si256(x, y);
        if constexpr (Op == '^') x = _mm256_xor_si256(x, y);
        _mm256_storeu_si256((__m256i *)(dst + i), x);
    }
    for (; i < m; ++i) {
        if constexpr (Op == '&') dst[i] &= src[i];
        if constexpr (Op == '|') dst[i] |= src[i];
        if constexpr (Op == '^') dst[i] ^= src[i];
    }
}

__attribute__((target("avx2"))) inline bool all_full_words_avx2(const Word *src, int m) {
    const __m256i ones = _mm256_set1_epi64x(-1);
    int i = 0;
    for (; i + 4 <= m; i += 4) {
        __m256i x = _mm256_loadu_si256((const __m256i *)(src + i));
        __m256i eq = _mm256_cmpeq_epi64(x, ones);
        if (_mm256_movemask_epi8(eq) != -1) return false;
    }
    for (; i < m; ++i) {
        if (src[i] != ~0ULL) return false;
    }
    return true;
}
#endif

inline bool has_avx2() {
    return FIRIEXP_SIMD_HAS_AVX2();
}
}

namespace matrix_mod2_detail { struct BitsetAccess; }

class DynamicBitset {
    friend struct matrix_mod2_detail::BitsetAccess;

    static constexpr int B = 64;
    using Word = unsigned long long;

    int n;
    vector<Word> a;

    static int ctz(Word x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctzll(x);
#else
        return bitset_count_detail::ones((x & -x) - 1);
#endif
    }

    static int clz(Word x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_clzll(x);
#else
        int bits = 0;
        for (; x; x >>= 1) ++bits;
        return B - bits;
#endif
    }

    template<bitset_count_detail::Operation Op>
    int count_words(const Word *other) const {
        using namespace bitset_count_detail;
        int m = int(a.size());
#if FIRIEXP_HAS_X86_SIMD
        if (m >= popcnt_threshold_words) return count_dispatched<Op>(a.data(), m, other);
#endif
        return count_scalar<Op>(a.data(), m, other);
    }

    template<char Op>
    DynamicBitset &combine(const DynamicBitset &r, int first) {
        int m = int(a.size());
        assert(n == r.n && 0 <= first && first <= m);
        Word *p = a.data();
        const Word *q = r.a.data();
#if FIRIEXP_HAS_X86_SIMD
        if (m - first >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            dynamic_bitset_detail::combine<Op>(p + first, q + first, m - first);
            return *this;
        }
#endif
        for (int i = first; i < m; ++i) {
            if constexpr (Op == '&') p[i] &= q[i];
            if constexpr (Op == '|') p[i] |= q[i];
            if constexpr (Op == '^') p[i] ^= q[i];
        }
        return *this;
    }

    Word tail_mask() const {
        int rem = n & (B - 1);
        return rem ? ((1ULL << rem) - 1) : ~0ULL;
    }

    void normalize() {
        if (!a.empty()) a.back() &= tail_mask();
    }

    template<class F>
    void update_range(int l, int r, F apply) {
        assert(0 <= l && l <= r && r <= size());
        if (l == r) return;
        int first = l >> 6, last = (r - 1) >> 6;
        Word low = ~0ULL << (l & 63);
        Word high = ~0ULL >> (63 - ((r - 1) & 63));
        if (first == last) {
            apply(a[first], low & high);
            return;
        }
        apply(a[first], low);
        for (int i = first + 1; i < last; ++i) apply(a[i], ~0ULL);
        apply(a[last], high);
    }

    template<bool Left, char Op>
    DynamicBitset &shift(int s) {
        if (s <= 0) {
            if constexpr (Op == '^') reset();
            return *this;
        }
        if (s >= n) {
            if constexpr (Op == '=') reset();
            return *this;
        }
        int words = int(a.size()), block = s >> 6, rem = s & 63;
        int len = words - block;
        if constexpr (Op == '=' && Left) {
            if (s == 1 && (words < 32 || !dynamic_bitset_detail::has_avx2())) {
                Word carry = 0;
                for (Word &v : a) {
                    Word next = v >> (B - 1);
                    v = (v << 1) | carry;
                    carry = next;
                }
                normalize();
                return *this;
            }
        }
#if FIRIEXP_HAS_X86_SIMD
        using bitset_shift_detail::Operation;
        constexpr auto op = Op == '=' ? Operation::Assign : Op == '|' ? Operation::Or : Operation::Xor;
        if (rem && len >= bitset_shift_detail::threshold_words && dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<Left, op>(a.data(), words, block, rem);
            if constexpr (Left) normalize();
            return *this;
        }
#endif
        auto store = [](Word &to, Word x) {
            if constexpr (Op == '=') to = x;
            if constexpr (Op == '|') to |= x;
            if constexpr (Op == '^') to ^= x;
        };
        Word *dst = a.data() + (Left ? block : 0);
        const Word *src = a.data() + (Left ? 0 : block);
        if (!rem) {
            if constexpr (Op == '=') memmove(dst, src, sizeof(Word) * len);
            else if constexpr (Left) {
                for (int i = len - 1; i >= 0; --i) store(dst[i], src[i]);
            } else {
                for (int i = 0; i < len; ++i) store(dst[i], src[i]);
            }
        } else if constexpr (Left) {
            for (int i = len - 1; i > 0; --i)
                store(dst[i], (src[i] << rem) | (src[i - 1] >> (B - rem)));
            store(dst[0], src[0] << rem);
        } else {
            for (int i = 0; i + 1 < len; ++i)
                store(dst[i], (src[i] >> rem) | (src[i + 1] << (B - rem)));
            store(dst[len - 1], src[len - 1] >> rem);
        }
        if constexpr (Op == '=') fill_n(a.data() + (Left ? 0 : len), block, 0);
        if constexpr (Left) normalize();
        return *this;
    }

public:
    DynamicBitset() : n(0) {}
    explicit DynamicBitset(int n, bool x = false) : n(n), a(dynamic_bitset_detail::word_count(n), x ? ~0ULL : 0ULL) {
        normalize();
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }

    void reset() {
        fill(a.begin(), a.end(), 0);
    }
    void set() {
        fill(a.begin(), a.end(), ~0ULL);
        normalize();
    }
    void flip() {
        Word *p = a.data();
        int m = (int)a.size();
        for (int i = 0; i < m; ++i) p[i] = ~p[i];
        normalize();
    }

    Word word(int i) const {
        assert(0 <= i && i < int(a.size()));
        return a[i];
    }

    bool test(int k) const {
        return (a[k >> 6] >> (k & 63)) & 1ULL;
    }
    void set(int k) {
        a[k >> 6] |= 1ULL << (k & 63);
    }
    void reset(int k) {
        a[k >> 6] &= ~(1ULL << (k & 63));
    }
    void flip(int k) {
        a[k >> 6] ^= 1ULL << (k & 63);
    }
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((always_inline))
#endif
    void assign(int k, bool x) {
        assert(0 <= k && k < n);
        Word mask = 1ULL << (k & 63);
        Word &w = a[k >> 6];
        Word diff = w ^ -Word(x);
        if (diff) w ^= diff & mask;
    }

    void set(int l, int r) {
        update_range(l, r, [](Word &x, Word mask) { x |= mask; });
    }
    void reset(int l, int r) {
        update_range(l, r, [](Word &x, Word mask) { x &= ~mask; });
    }
    void flip(int l, int r) {
        update_range(l, r, [](Word &x, Word mask) { x ^= mask; });
    }

    bool any() const {
        int m = (int)a.size();
        const Word *p = a.data();
#if FIRIEXP_HAS_X86_SIMD
        if (m >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            return bitset_count_detail::any_avx2(p, m);
        }
#endif
        for (int i = 0; i < m; ++i) {
            if (p[i]) return true;
        }
        return false;
    }
    bool none() const { return !any(); }
    bool all() const {
        int m = (int)a.size();
        if (m == 0) return true;
        const Word *p = a.data();
#if FIRIEXP_HAS_X86_SIMD
        if (m > 1 + dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            if (!dynamic_bitset_detail::all_full_words_avx2(p, m - 1)) return false;
        } else
#endif
        {
            for (int i = 0; i + 1 < m; ++i) {
                if (p[i] != ~0ULL) return false;
            }
        }
        return p[m - 1] == tail_mask();
    }
    int count() const {
        return count_words<bitset_count_detail::Operation::Identity>(nullptr);
    }
    int count_and(const DynamicBitset &other) const {
        assert(n == other.n);
        return count_words<bitset_count_detail::Operation::And>(other.a.data());
    }
    int count_xor(const DynamicBitset &other) const {
        assert(n == other.n);
        return count_words<bitset_count_detail::Operation::Xor>(other.a.data());
    }

    bool intersects(const DynamicBitset &other) const {
        assert(n == other.n);
        const Word *p = a.data(), *q = other.a.data();
        int m = (int)a.size();
#if FIRIEXP_HAS_X86_SIMD
        if (m >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            return bitset_count_detail::intersects_avx2(p, q, m);
        }
#endif
        for (int i = 0; i < m; ++i) {
            if (p[i] & q[i]) return true;
        }
        return false;
    }

    int find_first() const {
        int m = (int)a.size();
        const Word *p = a.data();
        for (int i = 0; i < m; ++i) {
            if (p[i]) return (i << 6) + ctz(p[i]);
        }
        return -1;
    }
    int find_last() const {
        const Word *p = a.data();
        for (int i = (int)a.size() - 1; i >= 0; --i) {
            if (p[i]) return (i << 6) + (B - 1 - clz(p[i]));
        }
        return -1;
    }
    int find_next(int k) const {
        ++k;
        if (k >= n) return -1;
        const Word *p = a.data();
        int i = k >> 6;
        Word x = p[i] & (~0ULL << (k & 63));
        if (x) return (i << 6) + ctz(x);
        int m = (int)a.size();
        for (++i; i < m; ++i) {
            if (p[i]) return (i << 6) + ctz(p[i]);
        }
        return -1;
    }
    int find_prev(int k) const {
        --k;
        if (k < 0) return -1;
        const Word *p = a.data();
        int i = k >> 6;
        int rem = k & 63;
        Word mask = rem == B - 1 ? ~0ULL : ((1ULL << (rem + 1)) - 1);
        Word x = p[i] & mask;
        if (x) return (i << 6) + (B - 1 - clz(x));
        for (--i; i >= 0; --i) {
            if (p[i]) return (i << 6) + (B - 1 - clz(p[i]));
        }
        return -1;
    }

    DynamicBitset &operator&=(const DynamicBitset &r) { return combine<'&'>(r, 0); }
    DynamicBitset &operator|=(const DynamicBitset &r) { return combine<'|'>(r, 0); }
    DynamicBitset &xor_from_word(const DynamicBitset &r, int first_word) {
        return combine<'^'>(r, first_word);
    }
    DynamicBitset &operator^=(const DynamicBitset &r) {
        return xor_from_word(r, 0);
    }

    friend DynamicBitset operator&(DynamicBitset l, const DynamicBitset &r) { l &= r; return l; }
    friend DynamicBitset operator|(DynamicBitset l, const DynamicBitset &r) { l |= r; return l; }
    friend DynamicBitset operator^(DynamicBitset l, const DynamicBitset &r) { l ^= r; return l; }

    DynamicBitset &operator<<=(int s) { return shift<true, '='>(s); }
    DynamicBitset &operator>>=(int s) { return shift<false, '='>(s); }
    DynamicBitset &or_shift_left(int s) { return shift<true, '|'>(s); }
    DynamicBitset &or_shift_right(int s) { return shift<false, '|'>(s); }
    DynamicBitset &xor_shift_left(int s) { return shift<true, '^'>(s); }
    DynamicBitset &xor_shift_right(int s) { return shift<false, '^'>(s); }

    friend DynamicBitset operator<<(DynamicBitset l, int s) { l <<= s; return l; }
    friend DynamicBitset operator>>(DynamicBitset l, int s) { l >>= s; return l; }
};

/**
 * @brief 動的bitset(Dynamic Bitset)
 */

#endif
