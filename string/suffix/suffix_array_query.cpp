#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_QUERY_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_QUERY_CPP

#include "suffix_array.cpp"
#include "../../datastructure/static_range/sparsetable.cpp"

class SuffixArrayQuery {
    struct Minimum {
        using T = int;
        static int f(int a, int b) { return min(a, b); }
    };
    int n;
    vector<int> rank;
    SparseTable<Minimum> rmq;

    template<class Sequence>
    void initialize(const Sequence& s, const vector<int>& sa) {
        n = (int)s.size();
        rank.resize(n);
        for (int i = 0; i < n; ++i) rank[sa[i]] = i;
        rmq.build(suffix_array_detail::lcp_with_rank(s, sa, rank));
    }

public:
    explicit SuffixArrayQuery(const string& s) { initialize(s, suffix_array(s)); }

    template<class T>
    explicit SuffixArrayQuery(const vector<T>& s) { initialize(s, suffix_array(s)); }

    template<class Sequence>
    explicit SuffixArrayQuery(const SuffixArray<Sequence>& sa) { initialize(sa.text, sa.array()); }

    int suffix_rank(int i) const { return rank[i]; }

    int lce(int i, int j) const {
        if (i == j) return n - i;
        if (i == n || j == n) return 0;
        int a = rank[i], b = rank[j];
        if (a > b) swap(a, b);
        return rmq.query(a, b);
    }

    pair<int, int> equal_range(int l, int r) const {
        if (l == r) return {0, n};
        int k = rank[l], len = r - l;
        int low = 0, high = k;
        while (low < high) {
            int mid = low + (high - low) / 2;
            if (rmq.query(mid, k) >= len) high = mid;
            else low = mid + 1;
        }
        int first = low;
        low = k + 1;
        high = n;
        while (low < high) {
            int mid = low + (high - low) / 2;
            if (rmq.query(k, mid) >= len) low = mid + 1;
            else high = mid;
        }
        return {first, low};
    }

    int compare(int l1, int r1, int l2, int r2) const {
        int len1 = r1 - l1, len2 = r2 - l2;
        if (lce(l1, l2) >= min(len1, len2))
            return (len1 > len2) - (len1 < len2);
        return rank[l1] < rank[l2] ? -1 : 1;
    }
};

#endif

/**
 * @brief 最長共通接頭辞・部分文字列の辞書順比較
 */
