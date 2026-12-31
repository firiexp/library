#ifndef FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_WILDCARD_PATTERN_MATCHING_CPP
#define FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_WILDCARD_PATTERN_MATCHING_CPP

#include "../../math/internal/ntt_radix4.cpp"

namespace wildcard_pattern_matching_detail {
using U = unsigned long long;

inline int period(const string &s, int bound) {
    int n = (int)s.size();
    bound = min(bound, n / 2);
    for (int k = 1; k <= bound; ++k) {
        if (s.compare(0, bound, s, k, bound)) continue;
        return s.compare(0, n - k, s, k, n - k) ? 0 : k;
    }
    return 0;
}

inline bool check(const char *s, const string &p, char wildcard, int &budget) {
    for (char c : p) {
        if (--budget < 0) return true;
        if (c != wildcard && *s != wildcard && *s != c) return false;
        ++s;
    }
    return true;
}

inline void slide(const string &s, const string &p, unsigned char wild, int len, vector<int> &res) {
    U masks[256]{};
    for (int j = 0; j < len; ++j) masks[(unsigned char)p[j]] |= 1ULL << ((len - j) % len);
    auto allowed = [&](int i) {
        int c = (unsigned char)s[i], shift = i % len;
        if (c == wild) return ~0ULL;
        U bits = masks[c] | masks[wild];
        return (bits << shift) | (bits >> (len - shift));
    };
    int m = (int)p.size(), size = (int)res.size();
    vector<U> suffix(m);
    for (int i = 0; i < size; i += m) {
        U mask = ~0ULL;
        for (int j = m - 1; j >= 0; --j) suffix[j] = mask &= allowed(i + j);
        mask = ~0ULL;
        for (int j = 0; j < min(m, size - i); ++j) {
            if (j) mask &= allowed(i + m + j - 1);
            res[i + j] = (mask & suffix[j]) >> ((i + j) % len) & 1;
        }
    }
}

inline bool filter(const string &s, const string &p, unsigned char wild, int key, vector<int> &res) {
    int n = (int)s.size(), m = (int)p.size();
    int stride = (m + 126) / 127;
    int pos[2048], cnt = 0;
    for (int i = 0; i < stride && cnt < 2048; ++i) {
        for (int j = i; j < m && cnt < 2048; j += stride) {
            if ((unsigned char)p[j] == key) pos[cnt++] = j;
        }
    }
    vector<U> match((n + 63) / 64 + 1);
    for (int i = 0; i < n; ++i) {
        int c = (unsigned char)s[i];
        match[i / 64] |= U(c == wild || c == key) << (i & 63);
    }
    int budget = 2 * n;
    for (int i = 0; i <= n - m; i += 64) {
        U v = ~0ULL;
        for (int j = 0; j < cnt; ++j) {
            int k = (i + pos[j]) / 64, shift = pos[j] & 63;
            U ok = match[k] >> shift;
            if (shift) ok |= match[k + 1] << (64 - shift);
            v &= ok;
            if (!v) break;
            if (j == 63 && v == ~0ULL) return false;
        }
        int end = min(i + 64, n - m + 1);
        if (!v) {
            fill(res.begin() + i, res.begin() + end, 0);
            continue;
        }
        for (int j = i; j < end; ++j, v >>= 1) {
            res[j] = (v & 1) && check(s.data() + j, p, char(wild), budget);
            if (budget < 0) return false;
        }
    }
    return true;
}

struct Word {
    unsigned val;
    static Word raw(unsigned x) { return {x}; }
};

template<unsigned Mod>
inline bool filter_matches(const string &s, const string &p, const unsigned *id,
                           unsigned char wild, vector<int> &res, int only = -1) {
    NttPlan<Mod, 3, Word> plan;
    int n = (int)s.size(), m = (int)p.size(), size = 1;
    while (size < n) size *= 2;
    Word t[4][256]{};
    for (int c = 0; c < 256; ++c) if (c != wild) {
        unsigned x = id[c];
        t[0][c] = {1};
        t[1][c] = {x};
        t[2][c] = {x * x};
        t[3][c] = {x ? Mod - 2 * x : 0};
    }
    vector<Word> a(size), b(size), score(size);
    for (int k = 0; k < 3; ++k) {
        if (only != -1 && k != only) continue;
        fill(a.begin() + n, a.end(), Word{});
        fill(b.begin() + m, b.end(), Word{});
        for (int i = 0; i < n; ++i) a[i] = t[k][(unsigned char)s[i]];
        for (int i = 0; i < m; ++i) b[m - 1 - i] = t[k == 1 ? 3 : 2 - k][(unsigned char)p[i]];
        plan.transform(a, false);
        plan.transform(b, false);
        for (int i = 0; i < size; ++i) score[i].val = (score[i].val + 1ULL * a[i].val * b[i].val) % Mod;
    }
    plan.transform(score, true);
    bool any = false;
    for (int i = 0; i <= n - m; ++i) {
        res[i] &= score[i + m - 1].val == 0;
        any |= res[i] != 0;
    }
    return any;
}

inline void match(const string &s, const string &p, unsigned char wild, vector<int> &res) {
    int x[256]{}, y[256]{};
    for (unsigned char c : s) ++x[c];
    for (unsigned char c : p) ++y[c];
    int n = int(s.size()) - x[wild], m = int(p.size()) - y[wild];
    x[wild] = y[wild] = 0;
    long long count = 0;
    int key = 0, best = 0;
    for (int c = 0; c < 256; ++c) {
        count += 1LL * (n - x[c]) * y[c];
        int score = (n - x[c]) * min(y[c], 96);
        if (score > best) best = score, key = c;
    }
    if (!count) return;
    if (count > 24 * (int)s.size()) {
        if (filter(s, p, wild, key, res)) return;
        unsigned id[256]{};
        int width = -1, alone = -1, only = -1;
        for (int c = 0; c < 256; ++c) {
            if (x[c] || y[c]) id[c] = ++width;
            if (x[c] == n) alone = c, only = 0;
            if (y[c] == m) alone = c, only = 2;
        }
        if (alone != -1) {
            for (int c = 0; c < 256; ++c) id[c] = c != alone;
            width = 1;
        }
        bool any = filter_matches<998244353>(s, p, id, wild, res, only);
        if (any && 1LL * min(m, n) * width * width >= 998244353) filter_matches<1004535809>(s, p, id, wild, res);
        return;
    }
    vector<int> at[256], used;
    for (int c = 0; c < 256; ++c) if (x[c]) {
        at[c].reserve(x[c]);
        used.push_back(c);
    }
    for (int i = 0; i < (int)s.size(); ++i) if ((unsigned char)s[i] != wild) at[(unsigned char)s[i]].push_back(i);
    for (int j = 0; j < (int)p.size(); ++j) {
        unsigned char c = p[j];
        if (c == wild) continue;
        for (int d : used) if (d != c) {
            for (int i : at[d]) if (unsigned(i - j) < res.size()) res[i - j] = 0;
        }
    }
}

}

inline vector<int> wildcard_pattern_matching(const string &s, const string &p, char wildcard = '*') {
    using namespace wildcard_pattern_matching_detail;
    int n = (int)s.size(), m = (int)p.size();
    if (m > n) return {};
    int size = n - m + 1;
    vector<int> res(size, 1);
    auto wild = [&](char c) { return c == wildcard; };
    if (all_of(p.begin(), p.end(), wild) || all_of(s.begin(), s.end(), wild)) return res;
    assert(n <= (1 << 21));
    int len = 1;
    while (len * len <= 4 * n) len *= 2;
    int step = n <= 256 || min(m, size) <= 16 ? size : period(s, len);
    if (step) {
        int budget = 4 * n;
        for (int i = 0; i < min(size, step) && budget >= 0; ++i) res[i] = check(s.data() + i, p, wildcard, budget);
        if (budget >= 0) {
            for (int i = step; i < size; ++i) res[i] = res[i - step];
            return res;
        }
    }
    if (int k = period(p, 63)) slide(s, p, wildcard, k, res);
    else match(s, p, wildcard, res);
    return res;
}

#endif

/**
 * @brief ワイルドカード付きパターン照合
 */
