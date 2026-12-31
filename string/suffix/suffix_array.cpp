#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_ARRAY_CPP

namespace suffix_array_detail {

template<class T>
inline vector<int> sa_is(const T* s, int n, int upper) {
    if (n <= 1) return vector<int>(n, 0);
    if (n == 2) return s[0] < s[1] ? vector<int>{0, 1} : vector<int>{1, 0};
    vector<int> sa(n, -1);
    enum { L, S, LMS };
    vector<unsigned char> type(n);
    for (int i = n - 2; i >= 0; --i)
        type[i] = (s[i] < s[i + 1]) | ((s[i] == s[i + 1]) & type[i + 1]);
    vector<int> lms;
    lms.reserve(n / 2);
    for (int i = 1; i < n; ++i) {
        if (type[i] == S && type[i - 1] == L) {
            type[i] = LMS;
            lms.push_back(i);
        }
    }
    if (lms.empty()) {
        if (type[0] == L) {
            iota(sa.rbegin(), sa.rend(), 0);
            return sa;
        }
        if (type[n - 2] == S) {
            iota(sa.begin(), sa.end(), 0);
            return sa;
        }
    }
    vector<int> start(size_t(upper) + 2);
    for (int i = 0; i < n; ++i) ++start[size_t(s[i]) + 1];
    for (size_t i = 1; i < start.size(); ++i) start[i] += start[i - 1];
    vector<int> buf;
    auto induce = [&]() {
        buf = start;
        for (auto it = lms.rbegin(); it != lms.rend(); ++it)
            sa[--buf[size_t(s[*it]) + 1]] = *it;
        buf = start;
        sa[buf[s[n - 1]]++] = n - 1;
        for (int i = 0; i < n; ++i) {
            int v = sa[i] - 1;
            if (v >= 0 && type[v] == L) sa[buf[s[v]]++] = v;
        }
        buf = start;
        for (int i = n - 1; i >= 0; --i) {
            int v = sa[i] - 1;
            if (v >= 0 && type[v] != L) sa[--buf[size_t(s[v]) + 1]] = v;
        }
    };
    induce();
    int m = lms.size();
    if (m <= 1) return sa;
    int k = 0;
    for (int i : sa) {
        sa[k] = i;
        k += type[i] == LMS;
    }
    int* label = sa.data() + m;
    for (int i = 1; i < m; ++i) label[lms[i - 1] / 2] = lms[i] - lms[i - 1] + 1;
    label[lms.back() / 2] = 0;
    int last = 0;
    for (int i = 1; i < m; ++i) {
        int l = sa[i - 1], r = sa[i];
        int len = label[l / 2];
        label[l / 2] = last;
        if (len != label[r / 2] || !equal(s + l, s + l + len, s + r)) ++last;
    }
    label[sa[m - 1] / 2] = last;
    if (last + 1 == m) {
        copy_n(sa.begin(), m, lms.begin());
    } else {
        for (int i = 0; i < m; ++i) sa[i] = label[lms[i] / 2];
        auto order = sa_is(sa.data(), m, last);
        for (int& i : order) i = lms[i];
        lms.swap(order);
    }
    fill(sa.begin(), sa.end(), -1);
    induce();
    return sa;
}

}

inline vector<int> suffix_array(const vector<int>& s, int upper) {
    return suffix_array_detail::sa_is(s.data(), s.size(), upper);
}

template<class T> inline vector<int> suffix_array(vector<T> const& s){
    int n = s.size();
    vector<int> idx(n);
    iota(idx.begin(),idx.end(), 0);
    sort(idx.begin(),idx.end(), [&](int l, int r){ return s[l] < s[r]; });
    vector<int> z(n);
    int now = 0;
    for (int i = 0; i < n; ++i) {
        if(i && s[idx[i-1]] != s[idx[i]]) now++;
        z[idx[i]] = now;
    }
    return suffix_array(z, now);
}

inline vector<int> suffix_array(const string& s){
    return suffix_array_detail::sa_is(reinterpret_cast<const unsigned char*>(s.data()), s.size(), 255);
}

namespace suffix_array_detail {

template<class Sequence>
inline vector<int> lcp_with_rank(const Sequence& s, const vector<int>& sa, const vector<int>& rank) {
    int n = s.size();
    if (n <= 1) return {};
    vector<int> lcp(n-1);
    int h = 0;
    for (int i = 0; i < n; ++i) {
        if(h > 0) h--;
        if(!rank[i]) continue;
        int j = sa[rank[i]-1];
        while(j+h < n && i+h < n && s[j+h] == s[i+h]) h++;
        lcp[rank[i]-1] = h;
    }
    return lcp;
}

template<class Sequence>
inline vector<int> build_lcp(const Sequence& s, const vector<int>& sa) {
    int n = s.size();
    if (n <= 1) return {};
    vector<int> rank(n);
    for (int i = 0; i < n; ++i) rank[sa[i]] = i;
    return lcp_with_rank(s, sa, rank);
}

}

template<class T>
inline vector<int> lcp(const vector<T>& s, const vector<int>& sa) {
    return suffix_array_detail::build_lcp(s, sa);
}

inline vector<int> lcp(string const& s, vector<int> const& sa){
    return suffix_array_detail::build_lcp(s, sa);
}

template<class Sequence = string>
class SuffixArray {
    friend class SuffixArrayQuery;
    Sequence text;
    vector<int> sa;
    mutable vector<long long> distinct_prefix_sum;
    using Pattern = conditional_t<is_same_v<Sequence, string>, string_view, const Sequence&>;

public:
    explicit SuffixArray(Sequence s) : text(std::move(s)), sa(suffix_array(text)) {}

    int size() const { return sa.size(); }
    int operator[](int i) const { return sa[i]; }
    const vector<int>& array() const { return sa; }
    vector<int> lcp() const { return ::lcp(text, sa); }

    pair<int, int> kth_substring(long long k) const {
        if (k < 0 || sa.empty()) return {-1, -1};
        if (distinct_prefix_sum.empty()) {
            auto common = lcp();
            distinct_prefix_sum.reserve(size());
            long long total = 0;
            for (int i = 0; i < size(); ++i) {
                int shared = i == 0 ? 0 : common[i - 1];
                total += size() - sa[i] - shared;
                distinct_prefix_sum.push_back(total);
            }
        }
        auto it = upper_bound(distinct_prefix_sum.begin(), distinct_prefix_sum.end(), k);
        if (it == distinct_prefix_sum.end()) return {-1, -1};
        int start = sa[it - distinct_prefix_sum.begin()];
        int shorter_by = int(*it - 1 - k);
        return {start, size() - shorter_by};
    }

    pair<int, int> equal_range(Pattern pattern) const {
        int n = size();
        if (pattern.empty() || !n) return {0, n};
        auto less = [](const auto& a, const auto& b) {
            if constexpr (is_same_v<Sequence, string>) return (unsigned char)a < (unsigned char)b;
            else return a < b;
        };
        if (pattern.size() == 1) {
            auto l = lower_bound(sa.begin(), sa.end(), pattern[0], [&](int pos, const auto& c) {
                return less(text[pos], c);
            });
            auto r = upper_bound(l, sa.end(), pattern[0], [&](const auto& c, int pos) {
                return less(c, text[pos]);
            });
            return {int(l - sa.begin()), int(r - sa.begin())};
        }
        auto match = [&](int pos, int common) {
            int limit = min<size_t>(n - pos, pattern.size());
            for (; common < limit; ++common) {
                const auto& a = text[pos + common];
                const auto& b = pattern[common];
                if (less(a, b) || less(b, a)) break;
            }
            return common;
        };
        auto compare = [&](int pos, int& common) {
            common = match(pos, common);
            if (size_t(common) == pattern.size()) return 0;
            if (pos + common == n || less(text[pos + common], pattern[common])) return -1;
            return 1;
        };
        auto bound = [&](int l, int r, int common, bool upper) {
            while (l < r) {
                int m = l + (r - l) / 2;
                int matched = match(sa[m], common);
                bool full = size_t(matched) == pattern.size();
                if (!full) common = matched;
                if (full == upper) l = m + 1;
                else r = m;
            }
            return l;
        };
        int left_lcp = 0, right_lcp = 0;
        int first = compare(sa.front(), left_lcp);
        if (first > 0) return {0, 0};
        int last = compare(sa.back(), right_lcp);
        if (last < 0) return {n, n};
        if (first == 0) return {0, last == 0 ? n : bound(1, n - 1, right_lcp, true)};
        if (last == 0) return {bound(1, n - 1, left_lcp, false), n};

        int l = 1, r = n - 1;
        while (l < r) {
            int m = l + (r - l) / 2;
            int common = min(left_lcp, right_lcp);
            int order = compare(sa[m], common);
            if (order < 0) {
                l = m + 1;
                left_lcp = common;
            } else if (order > 0) {
                r = m;
                right_lcp = common;
            } else {
                return {bound(l, m, left_lcp, false), bound(m + 1, r, right_lcp, true)};
            }
        }
        return {l, l};
    }
};

SuffixArray(const char*) -> SuffixArray<string>;

/**
 * @brief Suffix Array
 */

#endif
