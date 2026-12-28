#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_MANACHER_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_MANACHER_CPP

#include "../../util/internal/sse2.cpp"

namespace manacher_detail {
template<int Odd>
inline vector<int> build(const string &s) {
    assert(s.size() <= size_t(numeric_limits<int>::max()));
    int n = int(s.size());
    vector<int> rad(n, Odd);
    int center = 0, right = 0;
    auto extend = [&](int i, int k) {
        if (i < right) {
            int mirror = rad[center - (i - center)];
            if (mirror != right - i) {
                rad[i] = min(mirror, right - i);
                return;
            }
            k = max(k, right - i);
        }
        int limit = min(i + Odd, n - i);
        while (k < limit && s[i - k - 1 + Odd] == s[i + k]) ++k;
        rad[i] = k;
        center = i;
        right = i + k;
    };
    int i = 1;
#if FIRIEXP_HAS_SSE2 && (defined(__GNUC__) || defined(__clang__))
    constexpr int width = 6;
    for (; i < min(width, n - Odd); ++i) extend(i, Odd);
    for (; i <= n - Odd - width - 15; i += 16) {
        auto mask = _mm_set1_epi8(-1);
        auto lengths = _mm_set1_epi8(Odd);
        for (int j = 0; j < width; ++j) {
            auto a = _mm_loadu_si128((const __m128i*)(s.data() + i - 1 - j));
            auto b = _mm_loadu_si128((const __m128i*)(s.data() + i + Odd + j));
            mask = _mm_and_si128(mask, _mm_cmpeq_epi8(a, b));
            lengths = _mm_sub_epi8(lengths, mask);
        }
        auto zero = _mm_setzero_si128();
        auto store = [&](int k, __m128i x) {
            _mm_storeu_si128((__m128i*)(rad.data() + k), _mm_unpacklo_epi16(x, zero));
            _mm_storeu_si128((__m128i*)(rad.data() + k + 4), _mm_unpackhi_epi16(x, zero));
        };
        store(i, _mm_unpacklo_epi8(lengths, zero));
        store(i + 8, _mm_unpackhi_epi8(lengths, zero));
        unsigned bits = _mm_movemask_epi8(mask);
        for (; bits; bits &= bits - 1) extend(i + __builtin_ctz(bits), Odd + width);
    }
#endif
    for (; i < n - Odd; ++i) extend(i, Odd);
    return rad;
}
}

inline vector<int> manacher(const string &s) { return manacher_detail::build<1>(s); }

struct PalindromeRadii {
    vector<int> odd, even;

    explicit PalindromeRadii(const string &s) : odd(manacher(s)), even(manacher_detail::build<0>(s)) {}

    bool is_palindrome(int l, int r) const {
        assert(0 <= l && l <= r && r <= int(odd.size()));
        int length = r - l;
        if (!length) return true;
        int center = l + length / 2;
        return length & 1 ? odd[center] >= length / 2 + 1 : even[center] >= length / 2;
    }
};

/**
 * @brief 最長回文半径(Manacher法)
 */

#endif
