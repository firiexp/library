#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_PAIR_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_PAIR_CPP

#include "suffix_array.cpp"

struct SubstringMatch {
    int s_l, s_r, t_l, t_r;
};

namespace lcs_pair_detail {

template<int W, char start>
inline SubstringMatch small(string_view s, string_view t) {
    using Bits = uint64_t;
    Bits mask[W]{}, hit = 0;
    int n = int(s.size()), m = int(t.size());
    for (int i = 0; i < n; ++i) mask[s[i] - start] |= Bits(1) << i;
    int best = 0, at = 0;
    for (int j = 0; best < n && j < m - best; ++j) {
        Bits b = mask[t[j] - start] & (mask[t[j + best] - start] >> best);
        if (!b) continue;
        int k = 1;
        while (k < n && k < m - j) {
            Bits next = b & (mask[t[j + k] - start] >> k);
            if (!next) break;
            b = next;
            ++k;
        }
        if (k > best) {
            best = k;
            at = j;
            hit = b;
        }
    }
    if (!hit) return {};
    int i = 0;
    while (!(hit & 1)) {
        ++i;
        hit >>= 1;
    }
    return {i, i + best, at, at + best};
}

using Key = uint64_t;

inline Key read8(const char *s) {
    Key v;
    memcpy(&v, s, 8);
    return v;
}

inline unsigned gram(const char *p, int k) {
    Key v = 0;
    if (k < 4) {
        for (int j = 0; j < k; ++j) v = v * 256 + (unsigned char)p[j];
    } else if (k < 8) {
        uint32_t a, b;
        memcpy(&a, p, 4);
        memcpy(&b, p + k - 4, 4);
        v = a + Key(b) * 0xb53f1659;
    } else {
        v = read8(p) + read8(p + k - 8) * 0xb53f1659;
        if (k > 16) v ^= read8(p + 8) * 0x85ebca77;
        if (k > 24) v += read8(p + 16) * 0x27d4eb2f;
    }
    return unsigned(((v ^ (v >> 30)) * 0x9e3779b97f4a7c15ULL) >> 32);
}

inline bool sample(string_view s, string_view t, int k, int a, SubstringMatch &ans) {
    struct Bucket {
        unsigned seen;
        int first;
    };
    int n = int(s.size()), m = int(t.size());
    int count = (n - k) / a + 1;
    size_t mask = 1;
    while (mask < size_t(count) * 2 / 3) mask *= 2;
    vector<Bucket> buckets(mask);
    vector<int> next(count);
    --mask;
    for (int u = count - 1; u >= 0; --u) {
        unsigned h = gram(s.data() + u * a, k);
        auto &b = buckets[h & mask];
        next[u] = b.first;
        b.first = u + 1;
        b.seen |= 1u << (h >> 27);
    }
    long long budget = 3LL * (n + m);
    int best = 0;
    for (int left = 0; left <= m - k; ) {
        for (int j = left; j < left + a && j <= m - k; ++j) {
            unsigned h = gram(t.data() + j, k);
            auto b = buckets[h & mask];
            if (!(b.seen & (1u << (h >> 27)))) continue;
            for (int u = b.first - 1; u >= 0; u = next[u] - 1) {
                if (--budget < 0) return false;
                int i = u * a, x = min(i, j), y = min(n - i, m - j);
                if (x + y <= best || memcmp(s.data() + i, t.data() + j, k) != 0) continue;
                int l = 0, r = k;
                while (l < x && s[i - l - 1] == t[j - l - 1]) ++l;
                if (l + y <= best) {
                    budget -= l;
                    continue;
                }
                while (r < y && s[i + r] == t[j + r]) ++r;
                budget -= l + r;
                if (l + r > best) {
                    best = l + r;
                    ans = {i - l, i + r, j - l, j + r};
                    if (best == n - (n == m)) return true;
                }
            }
        }
        left += max(1, (best - k + 2) / a) * a;
    }
    return best >= k + a - 2;
}

inline SubstringMatch exact(string_view s, string_view t) {
    int n = int(s.size()), m = int(t.size());
    vector<unsigned short> text;
    text.reserve(n + m + 1);
    for (unsigned char c : s) text.push_back(c);
    text.push_back(256);
    for (unsigned char c : t) text.push_back(c);
    int size = int(text.size());
    auto sa = suffix_array_detail::sa_is(text.data(), size, 256);
    vector<int> prev(size);
    prev[sa[0]] = -1;
    for (int i = 1; i < size; ++i) prev[sa[i]] = sa[i - 1];
    SubstringMatch ans{};
    int h = 0;
    for (int i = 0; i < size; ++i) {
        int j = prev[i];
        if (h > 0) --h;
        if (j < 0) continue;
        while (h < size - max(i, j) && text[i + h] == text[j + h]) ++h;
        if (h <= ans.s_r - ans.s_l) continue;
        int x = min(i, j), y = max(i, j);
        if (x < n && n < y) ans = {x, x + h, y - n - 1, y - n - 1 + h};
    }
    return ans;
}
}

template<int W = 256, char start = W == 256 ? numeric_limits<char>::min() : 'a'>
inline SubstringMatch longest_common_substring(string_view s, string_view t) {
    static_assert(0 < W && W <= 256);
    assert(s.size() < size_t(numeric_limits<int>::max()));
    assert(t.size() < size_t(numeric_limits<int>::max()) - s.size());
    if (s.size() > t.size()) {
        auto [l, r, a, b] = longest_common_substring<W, start>(t, s);
        return {a, b, l, r};
    }
    for ([[maybe_unused]] char c : s) assert(0 <= c - start && c - start < W);
    for ([[maybe_unused]] char c : t) assert(0 <= c - start && c - start < W);
    int n = int(s.size()), m = int(t.size());
    if (!n) return {};
    if (s == t.substr(0, n)) return {0, n, 0, n};
    if (n <= 64) return lcs_pair_detail::small<W, start>(s, t);
    bool freq[W]{};
    for (char c : s) freq[c - start] = true;
    int kinds = 0;
    for (bool x : freq) kinds += x;
    auto unary = [](string_view x, char target, int limit) {
        int best = 0, end = 0, len = 0;
        for (int j = 0; j < int(x.size()); ++j) {
            len = target == x[j] ? len + 1 : 0;
            if (len > best) {
                best = len;
                end = j + 1;
                if (len == limit) break;
            }
        }
        return pair<int, int>{end - best, best};
    };
    char target = s[0];
    if (kinds > 1) {
        int common = 0;
        for (char c : t) {
            if (freq[c - start] && (!common || c != target)) {
                target = c;
                if (++common == 2) break;
            }
        }
        if (!common) return {};
        if (common == 1) kinds = 1;
    }
    if (kinds == 1) {
        auto [i, a] = unary(s, target, n);
        auto [j, b] = unary(t, target, a);
        if (!b) return {};
        return {i, i + b, j, j + b};
    }
    int k = 0;
    for (long long z = 1; z < 8LL * n && k < 32; z *= kinds) ++k;
    SubstringMatch ans{};
    if (lcs_pair_detail::sample(s, t, k, (k + 1) / 3 + 1, ans)) return ans;
    for (int l = 0; l < m; l += n) {
        auto cur = lcs_pair_detail::exact(s, t.substr(l, 2ULL * n));
        if (cur.s_r - cur.s_l > ans.s_r - ans.s_l) {
            ans = {cur.s_l, cur.s_r, cur.t_l + l, cur.t_r + l};
        }
        if (ans.s_r - ans.s_l == n || m - l <= 2LL * n) break;
    }
    return ans;
}

#endif

/**
 * @brief 2文字列の最長共通部分文字列
 */
