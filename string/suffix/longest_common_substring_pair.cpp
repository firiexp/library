#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_PAIR_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_PAIR_CPP

#include "suffix_array.cpp"
#include "suffix_automaton.cpp"

template<int W = 256, char start = W == 256 ? numeric_limits<char>::min() : 'a'>
typename SuffixAutomaton<W, start>::SubstringMatch longest_common_substring(string_view s, string_view t) {
    using Match = typename SuffixAutomaton<W, start>::SubstringMatch;
    static_assert(0 < W && W <= 256);
    assert(s.size() + t.size() < numeric_limits<int>::max());
    if (s.size() > t.size()) {
        auto [l, r, a, b] = longest_common_substring<W, start>(t, s);
        return {a, b, l, r};
    }
    int n = s.size(), m = t.size();
    if (!n) return {};
    if (1LL * W * n < max(1LL << 23, 24LL * m))
        return SuffixAutomaton<W, start>(s).longest_common_substring(t);
    if (s == t) return {0, n, 0, n};
    unsigned char code[256] = {};
    int kinds = 0;
    for (unsigned char c : s) {
        if (!code[c]) {
            if (++kinds > 2) break;
            code[c] = kinds;
        }
    }
    if (kinds <= 2) {
        SuffixAutomaton<2, 1> sam;
        sam.reserve(n);
        for (unsigned char c : s) sam.add(code[c]);
        string mapped(m, 0);
        for (int i = 0; i < m; ++i) mapped[i] = code[(unsigned char)t[i]];
        auto r = sam.longest_common_substring(mapped);
        return {r.s_l, r.s_r, r.t_l, r.t_r};
    }
    vector<int> text;
    text.reserve(n + m + 1);
    for (unsigned char c : s) text.push_back(c);
    text.push_back(256);
    for (unsigned char c : t) text.push_back(c);
    auto sa = suffix_array(text, 256);
    auto common = lcp(text, sa);
    Match result{};
    for (int i = 0; i < n + m; ++i) {
        int len = common[i];
        if (len <= result.s_r - result.s_l) continue;
        int a = sa[i], b = sa[i + 1];
        if (a > b) swap(a, b);
        if (a < n && b > n) result = {a, a + len, b - n - 1, b - n - 1 + len};
    }
    return result;
}

#endif

/**
 * @brief 2文字列の最長共通部分文字列
 */
