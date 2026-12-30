#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_QUERY_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_QUERY_CPP

#include "suffix_array.cpp"
#include "../../datastructure/static_range/static_range_minimum.cpp"

class SuffixArrayQuery {
    int n;
    vector<int> rank;
    string letters;
    StaticRangeMinimum<int> rmq;

    template<class Sequence>
    void initialize(const Sequence& s, const vector<int>& sa) {
        n = (int)s.size();
        rank.resize(size_t(n) + 1);
        rank[n] = -1;
        for (int i = 0; i < n; ++i) rank[sa[i]] = i;
        rmq.build(suffix_array_detail::lcp_with_rank(s, sa, rank));
        if constexpr (is_same_v<Sequence, string>) letters = s;
    }

    int compare_parts(int l1, int r1, int l2, int r2) const {
        int len1 = r1 - l1, len2 = r2 - l2;
        int len = min(len1, len2);
        if (len <= 64) {
            if (lce(l1, l2) < len) return rank[l1] < rank[l2] ? -1 : 1;
        } else if (l1 != l2) {
            int a = rank[l1], b = rank[l2], l = min(a, b);
            int r = l + abs(a - b);
            if (rmq[r - 1] < len || rmq.query(l, r) < len) return a < b ? -1 : 1;
        }
        return (len1 > len2) - (len1 < len2);
    }

public:
    explicit SuffixArrayQuery(const string& s) { initialize(s, suffix_array(s)); }

    template<class T>
    explicit SuffixArrayQuery(const vector<T>& s) { initialize(s, suffix_array(s)); }

    template<class Sequence>
    explicit SuffixArrayQuery(const SuffixArray<Sequence>& sa) { initialize(sa.text, sa.array()); }

    int suffix_rank(int i) const {
        assert(0 <= i && i < n);
        return rank[i];
    }

    int lce(int i, int j) const {
        assert(0 <= i && i <= n && 0 <= j && j <= n);
        if (i == j) return n - i;
        if (i == n || j == n) return 0;
        if (!letters.empty() && letters[i] != letters[j]) return 0;
        int a = rank[i], b = rank[j], l = min(a, b);
        return rmq.query(l, l + abs(a - b));
    }

    pair<int, int> equal_range(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return {0, n};
        int k = rank[l], len = r - l;
        int left = k, right = k;
        int lo = k && rmq[k - 1] >= len ? 0 : k;
        int hi = k + 1 < n && rmq[k] >= len ? n - 1 : k;
        if (lo == hi) return {k, k + 1};
        auto check = [&](int i, int j) {
            bool before = i < left && rmq.query(i, k) < len;
            bool after = j > right && rmq.query(k, j) < len;
            if (before) lo = i + 1;
            else left = i;
            if (after) hi = j - 1;
            else right = j;
        };
        constexpr int step = 256;
        check(max(lo, left - step), right + min(step, hi - right));
        check(lo, hi);
        while (lo < left || right < hi)
            check(lo + (left - lo) / 2, hi - (hi - right) / 2);
        return {left, right + 1};
    }

    int compare(int l1, int r1, int l2, int r2) const {
        assert(0 <= l1 && l1 <= r1 && r1 <= n);
        assert(0 <= l2 && l2 <= r2 && r2 <= n);
        if (r1 == n && r2 == n) return l1 == l2 ? 0 : rank[l1] < rank[l2] ? -1 : 1;
        return compare_parts(l1, r1, l2, r2);
    }
};

#endif

/**
 * @brief 最長共通接頭辞・部分文字列の辞書順比較
 */
