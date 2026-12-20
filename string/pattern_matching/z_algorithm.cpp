#ifndef FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_Z_ALGORITHM_CPP
#define FIRIEXP_LIBRARY_STRING_PATTERN_MATCHING_Z_ALGORITHM_CPP

namespace z_algorithm_detail {

template<class Sequence>
void extend(const Sequence& text, const Sequence& pattern, int i, const vector<int>& z, vector<int>& res) {
    int n = (int)text.size(), m = (int)pattern.size();
    int len = 0;
    while (i < n) {
        if (!len) {
            while (i < n && !(pattern[0] == text[i])) ++i;
            if (i == n) break;
            len = 1;
        }
        while (len < n - i && len < m && pattern[len] == text[i + len]) ++len;
        res[i] = len;
        int j = 1;
        while (j < len && z[j] < len - j) {
            res[i + j] = z[j];
            ++j;
        }
        i += j;
        len -= j;
    }
}

template<class Sequence>
vector<int> z_array(const Sequence& s) {
    int n = (int)s.size();
    vector<int> res(n);
    if (n == 0) return res;
    res[0] = n;
    if (n == 1) return res;
    int first = 1;
    while (first < n && s[0] == s[first]) ++first;
    for (int i = 1; i < first; ++i) res[i] = first - i;
    extend(s, s, first, res, res);
    return res;
}

template<class Sequence>
vector<int> match(const Sequence& text, const Sequence& pattern) {
    int m = (int)pattern.size(), n = (int)text.size();
    vector<int> res(n);
    if (!m || !n) return res;
    if (m == 1) {
        for (int i = 0; i < n; ++i) res[i] = pattern[0] == text[i] ? 1 : 0;
        return res;
    }
    auto z = z_array(pattern);
    extend(text, pattern, 0, z, res);
    return res;
}

}

inline vector<int> z_algorithm(string_view s) {
    return z_algorithm_detail::z_array(s);
}

template<class T>
vector<int> z_algorithm(const vector<T>& s) {
    return z_algorithm_detail::z_array(s);
}

inline vector<int> z_match(string_view text, string_view pattern) {
    return z_algorithm_detail::match(text, pattern);
}

template<class T>
vector<int> z_match(const vector<T>& text, const vector<T>& pattern) {
    return z_algorithm_detail::match(text, pattern);
}

#endif

/**
 * @brief Z-Algorithm
 */
