#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_LYNDON_FACTORIZATION_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_LYNDON_FACTORIZATION_CPP

#include "../../util/internal/sse2.cpp"

inline vector<pair<int, int>> lyndon_factorization(const string &s) {
    assert(s.size() <= size_t(numeric_limits<int>::max()));
    int n = int(s.size());
    auto a = (const unsigned char *)s.data();
    vector<pair<int, int>> res;
    for (int i = 0; i < n;) {
        int j = i + 1, k = i;
#if FIRIEXP_HAS_SSE2 && (defined(__GNUC__) || defined(__clang__))
        auto load = [&](int pos) { return _mm_loadu_si128((const __m128i*)(a + pos)); };
        auto match = [](__m128i x, __m128i y) { return unsigned(_mm_movemask_epi8(_mm_cmpeq_epi8(x, y))); };
        auto low = _mm_set1_epi8(s[i]);
        int run = j <= n - 16 ? __builtin_ctz(~match(load(i), low)) : 1;
        while (j <= n - 16) {
            auto v = load(j);
            if (k == i) {
                unsigned bits = match(v, _mm_min_epu8(v, low));
                if (bits && run >= 2) {
                    unsigned smaller = bits ^ match(v, low);
                    unsigned mask = bits | -smaller | ~0xffffu;
                    for (int d = 1; 2 * d <= run; d *= 2) mask &= mask >> d;
                    bits &= mask;
                }
                if (!bits) {
                    j += 16;
                    continue;
                }
                j += __builtin_ctz(bits);
                if (a[j] < a[i] || j > n - 16) break;
                v = load(j);
            }
            int d = __builtin_ctz(~match(v, load(k)));
            j += d;
            k += d;
            if (d < 16) {
                if (a[k] > a[j]) break;
                k = i;
                ++j;
            }
        }
#endif
        while (j < n && a[k] <= a[j]) {
            k = a[k] == a[j] ? k + 1 : i;
            ++j;
        }
        int len = j - k;
        size_t size = res.size() + (k - i) / len + 1;
        if (size > res.capacity()) res.reserve(min(res.max_size(), max(size, res.size() * 2)));
        while (i <= k) {
            res.emplace_back(i, i + len);
            i += len;
        }
    }
    return res;
}

#endif

/**
 * @brief Lyndon分解(Lyndon Factorization)
 */
