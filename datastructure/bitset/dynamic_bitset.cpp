#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_DYNAMIC_BITSET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_DYNAMIC_BITSET_CPP

#include "bitset_count.cpp"
#include "internal/bitset_shift.cpp"

#if defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#endif

using namespace std;

namespace dynamic_bitset_detail {
using Word = unsigned long long;
constexpr int avx2_threshold_words = 8;

constexpr int word_count(int n) {
    return (n + 63LL) / 64;
}

#if defined(__x86_64__) || defined(_M_X64)
__attribute__((target("avx2"))) inline void and_assign_avx2(Word *dst, const Word *src, int m) {
    int i = 0;
    for (; i + 4 <= m; i += 4) {
        __m256i x = _mm256_loadu_si256((const __m256i *)(dst + i));
        __m256i y = _mm256_loadu_si256((const __m256i *)(src + i));
        _mm256_storeu_si256((__m256i *)(dst + i), _mm256_and_si256(x, y));
    }
    for (; i < m; ++i) dst[i] &= src[i];
}

__attribute__((target("avx2"))) inline void or_assign_avx2(Word *dst, const Word *src, int m) {
    int i = 0;
    for (; i + 4 <= m; i += 4) {
        __m256i x = _mm256_loadu_si256((const __m256i *)(dst + i));
        __m256i y = _mm256_loadu_si256((const __m256i *)(src + i));
        _mm256_storeu_si256((__m256i *)(dst + i), _mm256_or_si256(x, y));
    }
    for (; i < m; ++i) dst[i] |= src[i];
}

__attribute__((target("avx2"))) inline void xor_assign_avx2(Word *dst, const Word *src, int m) {
    int i = 0;
    for (; i + 4 <= m; i += 4) {
        __m256i x = _mm256_loadu_si256((const __m256i *)(dst + i));
        __m256i y = _mm256_loadu_si256((const __m256i *)(src + i));
        _mm256_storeu_si256((__m256i *)(dst + i), _mm256_xor_si256(x, y));
    }
    for (; i < m; ++i) dst[i] ^= src[i];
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

inline bool has_avx2() {
    static const bool cached = __builtin_cpu_supports("avx2");
    return cached;
}
#endif
}  // namespace dynamic_bitset_detail

namespace matrix_mod2_detail { struct BitsetAccess; }

class DynamicBitset {
    friend struct matrix_mod2_detail::BitsetAccess;

    static constexpr int B = 64;
    using Word = unsigned long long;

    int n;
    vector<Word> a;

    static int popcount(Word x) {
        return __builtin_popcountll(x);
    }
    static int ctz(Word x) {
        return __builtin_ctzll(x);
    }
    static int clz(Word x) {
        return __builtin_clzll(x);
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
    void assign(int k, bool x) {
        if (x) set(k);
        else reset(k);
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
#if defined(__x86_64__) || defined(_M_X64)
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
#if defined(__x86_64__) || defined(_M_X64)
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
        const Word *p = a.data();
        int m = (int)a.size();
        if (m <= 1) return m ? popcount(p[0]) : 0;
#if defined(__x86_64__) || defined(_M_X64)
        if (m >= bitset_count_detail::popcnt_threshold_words) {
            return bitset_count_detail::count_dispatched(p, m);
        }
#endif
        int res = 0;
        int i = 0;
        for (; i + 4 <= m; i += 4) {
            res += popcount(p[i + 0]) + popcount(p[i + 1]) + popcount(p[i + 2]) + popcount(p[i + 3]);
        }
        for (; i < m; ++i) res += popcount(p[i]);
        return res;
    }

    int count_and(const DynamicBitset &other) const {
        const Word *p = a.data(), *q = other.a.data();
        int m = (int)a.size();
        if (m <= 1) return m ? popcount(p[0] & q[0]) : 0;
#if defined(__x86_64__) || defined(_M_X64)
        if (m >= bitset_count_detail::popcnt_threshold_words) {
            return bitset_count_detail::count_dispatched<bitset_count_detail::Operation::And>(p, m, q);
        }
#endif
        int res = 0;
        int i = 0;
        for (; i + 4 <= m; i += 4) {
            res += popcount(p[i] & q[i]) + popcount(p[i + 1] & q[i + 1])
                 + popcount(p[i + 2] & q[i + 2]) + popcount(p[i + 3] & q[i + 3]);
        }
        for (; i < m; ++i) res += popcount(p[i] & q[i]);
        return res;
    }

    int count_xor(const DynamicBitset &other) const {
        if (this == &other) return 0;
        const Word *p = a.data(), *q = other.a.data();
        int m = (int)a.size();
        if (m <= 1) return m ? popcount(p[0] ^ q[0]) : 0;
#if defined(__x86_64__) || defined(_M_X64)
        if (m >= bitset_count_detail::popcnt_threshold_words) {
            return bitset_count_detail::count_dispatched<bitset_count_detail::Operation::Xor>(p, m, q);
        }
#endif
        int res = 0;
        int i = 0;
        for (; i + 4 <= m; i += 4) {
            res += popcount(p[i] ^ q[i]) + popcount(p[i + 1] ^ q[i + 1])
                 + popcount(p[i + 2] ^ q[i + 2]) + popcount(p[i + 3] ^ q[i + 3]);
        }
        for (; i < m; ++i) res += popcount(p[i] ^ q[i]);
        return res;
    }

    bool intersects(const DynamicBitset &other) const {
        const Word *p = a.data(), *q = other.a.data();
        int m = (int)a.size();
#if defined(__x86_64__) || defined(_M_X64)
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

    DynamicBitset &operator&=(const DynamicBitset &r) {
        Word *p = a.data();
        const Word *q = r.a.data();
        int m = (int)a.size();
#if defined(__x86_64__) || defined(_M_X64)
        if (m >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            dynamic_bitset_detail::and_assign_avx2(p, q, m);
            return *this;
        }
#endif
        for (int i = 0; i < m; ++i) p[i] &= q[i];
        return *this;
    }
    DynamicBitset &operator|=(const DynamicBitset &r) {
        Word *p = a.data();
        const Word *q = r.a.data();
        int m = (int)a.size();
#if defined(__x86_64__) || defined(_M_X64)
        if (m >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            dynamic_bitset_detail::or_assign_avx2(p, q, m);
            return *this;
        }
#endif
        for (int i = 0; i < m; ++i) p[i] |= q[i];
        return *this;
    }
    DynamicBitset &xor_from_word(const DynamicBitset &r, int first_word) {
        Word *p = a.data();
        const Word *q = r.a.data();
        int m = (int)a.size();
        assert(n == r.n && 0 <= first_word && first_word <= m);
#if defined(__x86_64__) || defined(_M_X64)
        if (m - first_word >= dynamic_bitset_detail::avx2_threshold_words && dynamic_bitset_detail::has_avx2()) {
            dynamic_bitset_detail::xor_assign_avx2(p + first_word, q + first_word, m - first_word);
            return *this;
        }
#endif
        for (int i = first_word; i < m; ++i) p[i] ^= q[i];
        return *this;
    }
    DynamicBitset &operator^=(const DynamicBitset &r) {
        return xor_from_word(r, 0);
    }

    friend DynamicBitset operator&(DynamicBitset l, const DynamicBitset &r) { l &= r; return l; }
    friend DynamicBitset operator|(DynamicBitset l, const DynamicBitset &r) { l |= r; return l; }
    friend DynamicBitset operator^(DynamicBitset l, const DynamicBitset &r) { l ^= r; return l; }

    DynamicBitset &operator<<=(int s) {
        if (s <= 0 || n == 0) return *this;
        if (s >= n) {
            reset();
            return *this;
        }
#if defined(__x86_64__) || defined(_M_X64)
        if ((s & 63) && (int)a.size() - (s >> 6) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<true, bitset_shift_detail::Operation::Assign>(
                a.data(), (int)a.size(), s >> 6, s & 63);
            normalize();
            return *this;
        }
#endif
        if (s == 1) {
            Word carry = 0;
            for (int i = 0; i < (int)a.size(); ++i) {
                Word next = a[i] >> (B - 1);
                a[i] = (a[i] << 1) | carry;
                carry = next;
            }
            normalize();
            return *this;
        }
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
        if (rem == 0) {
            memmove(a.data() + block, a.data(), sizeof(Word) * (m - block));
        } else {
            for (int i = m - 1; i > block; --i) {
                a[i] = (a[i - block] << rem) | (a[i - block - 1] >> (B - rem));
            }
            a[block] = a[0] << rem;
        }
        fill(a.begin(), a.begin() + block, 0);
        normalize();
        return *this;
    }
    DynamicBitset &operator>>=(int s) {
        if (s <= 0 || n == 0) return *this;
        if (s >= n) {
            reset();
            return *this;
        }
#if defined(__x86_64__) || defined(_M_X64)
        if ((s & 63) && (int)a.size() - (s >> 6) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<false, bitset_shift_detail::Operation::Assign>(
                a.data(), (int)a.size(), s >> 6, s & 63);
            normalize();
            return *this;
        }
#endif
        if (s == 1) {
            int m = (int)a.size();
            for (int i = 0; i < m; ++i) {
                Word next = i + 1 < m ? (a[i + 1] << (B - 1)) : 0;
                a[i] = (a[i] >> 1) | next;
            }
            normalize();
            return *this;
        }
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
        if (rem == 0) {
            memmove(a.data(), a.data() + block, sizeof(Word) * (m - block));
        } else {
            int last = m - block - 1;
            for (int i = 0; i < last; ++i) {
                a[i] = (a[i + block] >> rem) | (a[i + block + 1] << (B - rem));
            }
            a[last] = a[m - 1] >> rem;
        }
        fill(a.begin() + (m - block), a.end(), 0);
        normalize();
        return *this;
    }

    DynamicBitset &or_shift_left(int s) {
        if (s <= 0 || s >= n) return *this;
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
#if defined(__x86_64__) || defined(_M_X64)
        if ((rem) && m - (block) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<true, bitset_shift_detail::Operation::Or>(
                a.data(), m, block, rem);
            normalize();
            return *this;
        }
#endif
        if (rem == 0) {
            for (int i = m - 1; i >= block; --i) a[i] |= a[i - block];
        } else {
            for (int i = m - 1; i > block; --i) {
                a[i] |= (a[i - block] << rem) | (a[i - block - 1] >> (B - rem));
            }
            a[block] |= a[0] << rem;
        }
        normalize();
        return *this;
    }

    DynamicBitset &or_shift_right(int s) {
        if (s <= 0 || s >= n) return *this;
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
#if defined(__x86_64__) || defined(_M_X64)
        if ((rem) && m - (block) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<false, bitset_shift_detail::Operation::Or>(
                a.data(), m, block, rem);
            normalize();
            return *this;
        }
#endif
        if (rem == 0) {
            for (int i = 0; i < m - block; ++i) a[i] |= a[i + block];
        } else {
            int last = m - block - 1;
            for (int i = 0; i < last; ++i) {
                a[i] |= (a[i + block] >> rem) | (a[i + block + 1] << (B - rem));
            }
            a[last] |= a[m - 1] >> rem;
        }
        return *this;
    }

    DynamicBitset &xor_shift_left(int s) {
        if (s <= 0) {
            reset();
            return *this;
        }
        if (s >= n) return *this;
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
#if defined(__x86_64__) || defined(_M_X64)
        if ((rem) && m - (block) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<true, bitset_shift_detail::Operation::Xor>(
                a.data(), m, block, rem);
            normalize();
            return *this;
        }
#endif
        if (rem == 0) {
            for (int i = m - 1; i >= block; --i) a[i] ^= a[i - block];
        } else {
            for (int i = m - 1; i > block; --i) {
                a[i] ^= (a[i - block] << rem) | (a[i - block - 1] >> (B - rem));
            }
            a[block] ^= a[0] << rem;
        }
        normalize();
        return *this;
    }

    DynamicBitset &xor_shift_right(int s) {
        if (s <= 0) {
            reset();
            return *this;
        }
        if (s >= n) return *this;
        int m = (int)a.size();
        int block = s >> 6;
        int rem = s & 63;
#if defined(__x86_64__) || defined(_M_X64)
        if ((rem) && m - (block) >= bitset_shift_detail::threshold_words &&
            dynamic_bitset_detail::has_avx2()) {
            bitset_shift_detail::shift<false, bitset_shift_detail::Operation::Xor>(
                a.data(), m, block, rem);
            normalize();
            return *this;
        }
#endif
        if (rem == 0) {
            for (int i = 0; i < m - block; ++i) a[i] ^= a[i + block];
        } else {
            int last = m - block - 1;
            for (int i = 0; i < last; ++i) {
                a[i] ^= (a[i + block] >> rem) | (a[i + block + 1] << (B - rem));
            }
            a[last] ^= a[m - 1] >> rem;
        }
        return *this;
    }

    friend DynamicBitset operator<<(DynamicBitset l, int s) { l <<= s; return l; }
    friend DynamicBitset operator>>(DynamicBitset l, int s) { l >>= s; return l; }
};

/**
 * @brief 動的bitset(Dynamic Bitset)
 */

#endif
