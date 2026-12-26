#ifndef FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_WILDCARD_PATTERN_MATCHING_CPP
#define FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_WILDCARD_PATTERN_MATCHING_CPP

#include "../../math/convolution/bounded_convolution.cpp"

namespace wildcard_pattern_matching_detail {
template<class Transform>
bool filter_matches(const string &text, const string &pattern, char wildcard,
                    const Transform &transform, vector<int> &result) {
    using mint = typename Transform::mint;
    int n = (int)text.size(), m = (int)pattern.size(), size = 1;
    while (size < n) size <<= 1;
    mint power[3][256] = {};
    for (int c = 0; c < 256; ++c) {
        if (c == (unsigned char)wildcard) continue;
        power[0][c] = mint::raw(1);
        power[1][c] = mint::raw(c);
        power[2][c] = mint::raw(c * c);
    }
    vector<mint> a(size), b(size), score(size);
    for (int k = 0; k < 3; ++k) {
        fill(a.begin() + n, a.end(), mint(0));
        fill(b.begin() + m, b.end(), mint(0));
        for (int i = 0; i < n; ++i) a[i] = power[k][(unsigned char)text[i]];
        for (int i = 0; i < m; ++i) b[m - 1 - i] = power[2 - k][(unsigned char)pattern[i]];
        transform.ntt(a, false);
        transform.ntt(b, false);
        for (int i = 0; i < size; ++i) {
            mint product = a[i] * b[i];
            if (k == 1) score[i] -= product + product;
            else score[i] += product;
        }
    }
    transform.ntt(score, true);
    bool any = false;
    for (int i = 0; i <= n - m; ++i) {
        result[i] &= score[i + m - 1].val == 0;
        any |= result[i] != 0;
    }
    return any;
}
}

inline vector<int> wildcard_pattern_matching(const string& text, const string& pattern, char wildcard = '*') {
    int n = (int)text.size(), m = (int)pattern.size();
    if (m > n) return {};
    if (m == 0) return vector<int>(n + 1, 1);
    assert(n <= (1 << 21));
    vector<int> result(n - m + 1, 1);
    auto wild = [&](char c) { return c == wildcard; };
    if (all_of(pattern.begin(), pattern.end(), wild) || all_of(text.begin(), text.end(), wild)) return result;
    if (n <= 128 || min(m, n - m + 1) <= 16) {
        for (int i = 0; i <= n - m; ++i) {
            for (int j = 0; j < m; ++j) {
                if (text[i + j] == wildcard || pattern[j] == wildcard || text[i + j] == pattern[j]) continue;
                result[i] = 0;
                break;
            }
        }
        return result;
    }
    bool used[256] = {};
    for (unsigned char c : text) used[c] = true;
    for (unsigned char c : pattern) used[c] = true;
    used[(unsigned char)wildcard] = false;
    int lo = 255, hi = 0;
    for (int c = 0; c < 256; ++c) {
        if (!used[c]) continue;
        lo = min(lo, c);
        hi = c;
    }
    if (lo == hi) return result;
    using wildcard_pattern_matching_detail::filter_matches;
    if (!filter_matches(text, pattern, wildcard, BoundedConvolution::internal::ntt1(), result)) return result;
    if (1LL * m * (hi - lo) * (hi - lo) >= BoundedConvolution::NTT1::MODV)
        filter_matches(text, pattern, wildcard, BoundedConvolution::internal::ntt2(), result);
    return result;
}

#endif

/**
 * @brief ワイルドカード付きパターン照合
 */
