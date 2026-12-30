#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/suffix/suffix_array.cpp"
#include "../string/suffix/suffix_array_query.cpp"
#include "../string/suffix/suffix_array.cpp"
#include "../string/suffix/suffix_array_query.cpp"

inline int convert(const string&) { return 42; }

template<class Sequence>
inline void check(const Sequence& s, const vector<int>& values) {
    auto original = s;
    const SuffixArray sa(s);
    const SuffixArrayQuery q(sa);
    assert(s == original);
    int n = (int)s.size();
    for (int i = 0; i < n; ++i) {
        int rank = 0;
        for (int j = 0; j < n; ++j)
            rank += lexicographical_compare(values.begin() + j, values.end(), values.begin() + i, values.end());
        assert(q.suffix_rank(i) == rank);
        assert(sa[rank] == i);
    }
    set<vector<int>> substrings;
    assert(sa.equal_range(Sequence{}) == make_pair(0, n));
    for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
        Sequence pattern(s.begin() + l, s.begin() + r);
        vector<int> expected(values.begin() + l, values.begin() + r);
        if (l < r) substrings.insert(expected);
        auto [first, last] = q.equal_range(l, r);
        assert(sa.equal_range(pattern) == make_pair(first, last));
        int count = 0;
        for (int i = 0; i < n; ++i) {
            bool matches = i + r - l <= n && equal(expected.begin(), expected.end(), values.begin() + i);
            count += matches;
            int rank = q.suffix_rank(i);
            assert(matches == (first <= rank && rank < last));
        }
        assert(last - first == count);
    }
    int k = 0;
    for (const auto& expected : substrings) {
        auto [l, r] = sa.kth_substring(k++);
        assert(0 <= l && l < r && r <= n);
        assert(vector<int>(values.begin() + l, values.begin() + r) == expected);
    }
    assert(sa.kth_substring(-1) == make_pair(-1, -1));
    assert(sa.kth_substring(k) == make_pair(-1, -1));
    for (int i = 0; i <= n; ++i) for (int j = 0; j <= n; ++j) {
        int common = 0;
        while (i + common < n && j + common < n && values[i + common] == values[j + common]) ++common;
        assert(q.lce(i, j) == common);
    }
    for (int l1 = 0; l1 <= n; ++l1) for (int r1 = l1; r1 <= n; ++r1)
        for (int l2 = 0; l2 <= n; ++l2) for (int r2 = l2; r2 <= n; ++r2) {
            vector<int> a(values.begin() + l1, values.begin() + r1);
            vector<int> b(values.begin() + l2, values.begin() + r2);
            assert(q.compare(l1, r1, l2, r2) == (a > b) - (a < b));
        }
}

int main() {
    assert(convert("banana") == 42);
    const SuffixArrayQuery empty(string{});
    assert(empty.compare(0, 0, 0, 0) == 0);
    for (int n : {1, 2, 7, 8, 9, 127, 128, 129, 255, 256, 257, 1023, 1024, 1025, 4096, 65537}) {
        const SuffixArrayQuery same(string(n, char(255)));
        for (int i = 0; i <= n; ++i) {
            assert(same.compare(i, n, i, n) == 0);
            assert(same.compare(i, n, n, n) == (i != n));
            assert(same.compare(n, n, i, n) == -(i != n));
            assert(same.compare(i, n, 0, n - i) == 0);
            if (i) assert(same.compare(i - 1, n, i, n) == 1);
            if (i < n) {
                assert(same.equal_range(i, n) == make_pair(n - i - 1, n));
                assert(same.equal_range(0, n - i) == make_pair(n - i - 1, n));
                int len = (n - i + 1) / 2;
                assert(same.equal_range(i, i + len) == make_pair(len - 1, n));
            }
        }
    }
    for (int k = 0; k < 129; ++k) {
        string text(258, '\0');
        text[129 + k] = char(255);
        SuffixArrayQuery from_string(text);
        SuffixArrayQuery from_vector(vector<unsigned char>(text.begin(), text.end()));
        for (int i = 0; i <= k; ++i) {
            assert(from_string.lce(i, 129 + i) == k - i);
            assert(from_vector.lce(i, 129 + i) == k - i);
            assert(from_string.compare(i, 129, 129 + i, 258) == -1);
            assert(from_vector.compare(129 + i, 258, i, 129) == 1);
            assert(from_string.compare(i, k, 129 + i, 129 + k) == 0);
        }
    }
    const SuffixArrayQuery detached(SuffixArray("banana"));
    assert(detached.lce(1, 3) == 3);
    for (int n = 0, total = 1; n <= 6; ++n, total *= 3) {
        for (int mask = 0; mask < total; ++mask) {
            string s;
            vector<int> values;
            int code = mask;
            for (int i = 0; i < n; ++i) {
                int value = vector<int>{0, 128, 255}[code % 3];
                code /= 3;
                s.push_back((char)value);
                values.push_back(value);
            }
            check(s, values);
        }
    }
    for (int n = 0; n <= 9; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            vector<int> values(n);
            for (int i = 0; i < n; ++i) values[i] = (mask >> i & 1) * 255;
            check(string(values.begin(), values.end()), values);
        }
    }
    check(vector<int>(9, -1), vector<int>(9, -1));
    mt19937 rng(146);
    for (int n : {259, 1025, 4097, 65535}) {
        string s(n, 'a');
        for (char& c : s) c += rng() % 3;
        SuffixArray sa(s);
        const SuffixArrayQuery q(sa);
        for (int i = 0; i < n; i += 7) {
            int len = min(n - i, 1 + int(rng() % 7));
            assert(q.equal_range(i, i + len) == sa.equal_range(s.substr(i, len)));
        }
    }
    for (int tc = 0; tc < 250; ++tc) {
        vector<int> values(rng() % 13);
        for (int& x : values) x = (int)(rng() % 9) - 4;
        check(values, values);
    }
    check(vector<int>{INT_MIN, 0, INT_MAX, INT_MIN}, {INT_MIN, 0, INT_MAX, INT_MIN});
    for (int alphabet : {1, 2, 256}) {
        int n = 1025;
        string s(n, '\0');
        for (char& c : s) c = char(rng() % alphabet);
        s.replace(n / 2, n / 2, s, 0, n / 2);
        const SuffixArrayQuery q(s);
        for (int tc = 0; tc < 1200; ++tc) {
            int l = rng() % (n + 1), i = rng() % (n + 1);
            int r = l + rng() % (n - l + 1), j = i + rng() % (n - i + 1);
            int h = 0;
            while (l + h < n && i + h < n && s[l + h] == s[i + h]) ++h;
            assert(q.lce(l, i) == h);
            int order = s.compare(l, r - l, s, i, j - i);
            assert(q.compare(l, r, i, j) == (order > 0) - (order < 0));
            int full = s.compare(l, n - l, s, i, n - i);
            assert(q.compare(l, n, i, n) == (full > 0) - (full < 0));
            int partial = s.compare(l, r - l, s, i, n - i);
            assert(q.compare(l, r, i, n) == (partial > 0) - (partial < 0));
            auto [first, last] = q.equal_range(l, r);
            for (int p = 0; p < n; ++p) {
                int k = q.suffix_rank(p);
                assert((first <= k && k < last) == (s.compare(p, r - l, s, l, r - l) == 0));
            }
        }
        assert(q.lce(0, n) == 0 && q.lce(n, n) == 0);
        assert(q.lce(0, n / 2) >= n / 2);
    }
}
