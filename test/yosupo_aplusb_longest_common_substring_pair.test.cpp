#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/suffix/longest_common_substring.cpp"
#include "../string/suffix/longest_common_substring_pair.cpp"

inline int naive(string_view s, string_view t) {
    int best = 0;
    for (int i = 0; i < (int)s.size(); ++i) {
        for (int j = 0; j < (int)t.size(); ++j) {
            int k = 0;
            while (i + k < (int)s.size() && j + k < (int)t.size() && s[i + k] == t[j + k]) ++k;
            best = max(best, k);
        }
    }
    return best;
}

template<class Match>
inline void check(string_view s, string_view t, Match match, int length) {
    auto [a, b, c, d] = match;
    assert(0 <= a && a <= b && b <= (int)s.size());
    assert(0 <= c && c <= d && d <= (int)t.size());
    assert(b - a == length && d - c == length);
    assert(s.substr(a, length) == t.substr(c, length));
    if (!length) assert(!a && !c);
}

inline int dp_length(string_view s, string_view t) {
    vector<int> d(s.size() + 1);
    int best = 0;
    for (char c : t) {
        for (int i = int(s.size()); i; --i) {
            d[i] = s[i - 1] == c ? d[i - 1] + 1 : 0;
            best = max(best, d[i]);
        }
    }
    return best;
}

int main() {
    vector<string> words{""};
    for (int i = 0; i < (int)words.size(); ++i) {
        if (words[i].size() == 4) break;
        for (char c : {'A', 'B', 'C'}) words.push_back(words[i] + c);
    }
    for (const auto& s : words) for (const auto& t : words) {
        int best = naive(s, t);
        check(s, t, longest_common_substring<3, 'A'>(s, t), best);
        check(s, t, longest_common_substring(s, t), best);
    }
    mt19937 rng(6109);
    for (int i = 0; i < 2000; ++i) {
        string s(rng() % 25, 0), t(rng() % 25, 0);
        for (char& c : s) c = char(rng() % 256);
        for (char& c : t) c = char(rng() % 256);
        check(s, t, longest_common_substring(s, t), naive(s, t));
    }
    string s(40000, 0);
    for (int i = 0; i < (int)s.size(); ++i) s[i] = char(i % 256);
    string t = s.substr(1) + s.substr(0, 1);
    check(s, t, longest_common_substring(s, t), s.size() - 1);
    check(t, s, longest_common_substring(t, s), s.size() - 1);
    check(s, s, longest_common_substring(s, s), s.size());
    for (int i = 0; i < (int)s.size(); ++i) s[i] = char(i % 2 ? 255 : 0);
    t = "x" + s + "y";
    check(s, t, longest_common_substring(s, t), s.size());
    check(t, s, longest_common_substring(t, s), s.size());
    t.assign(s.size(), 'x');
    check(s, t, longest_common_substring(s, t), 0);
    for (int n : {1, 2, 31, 32, 63, 64, 65, 66, 127, 128, 129, 257, 511, 1024}) {
        for (int kinds : {2, 3, 8, 26, 128, 256}) {
            for (int mode = 0; mode < 4; ++mode) {
                string a(n, 0), b(n * 2 + mode - 1, 0);
                for (char &c : a) c = char(rng() % kinds);
                for (char &c : b) c = char(rng() % kinds);
                if (mode == 1) b.replace(n - 1, n, a);
                if (mode == 2) b.replace(n + 1, n, a);
                if (mode == 3) {
                    for (int j = 1; j < n; ++j) a[j] = a[j % 5];
                    for (int j = 0; j < int(b.size()); ++j) b[j] = a[(j + 3) % min(5, n)];
                    b[n] = char(255);
                }
                int len = dp_length(a, b);
                check(a, b, longest_common_substring(a, b), len);
                check(b, a, longest_common_substring(b, a), len);
                if (kinds <= 128 && mode != 3) check(a, b, longest_common_substring<128, 0>(a, b), len);
                check(a, b, lcs_pair_detail::exact(a, b), len);
            }
        }
    }
    for (int it = 0; it < 500; ++it) {
        int n = 80 + rng() % 70, m = n + 1 + rng() % 270, kinds = 2 + rng() % 4;
        string a(n, 'A'), b(m, 'A');
        for (char &c : a) c += rng() % kinds;
        for (char &c : b) c += rng() % kinds;
        int width = 1 + rng() % 32, stride = 1 + rng() % 15;
        int len = width + stride - 2 + int(rng() % 4);
        int x = rng() % (n - len + 1), y = rng() % (m - len + 1);
        b.replace(y, len, a.substr(x, len));
        SubstringMatch r{};
        bool complete = lcs_pair_detail::sample(a, b, width, stride, r);
        int want = dp_length(a, b);
        if (complete) check(a, b, r, want);
        check(a, b, longest_common_substring<5, 'A'>(a, b), want);
    }
    s = string(520, 'a') + "b" + string(870, 'a');
    t = string(300, 'c') + string(900, 'a') + string(140, 'd');
    check(s, t, longest_common_substring(s, t), 870);
    check(s, string(2400, 'z'), longest_common_substring(s, string(2400, 'z')), 0);
    s = string(200, 'a');
    t = string(50, 'b') + string(181, 'a');
    check(s, t, longest_common_substring(s, t), 181);
    for (int n : {65, 103, 257}) {
        s = string(n, 'a');
        t = string(8 * n + 1, 'b');
        s[n / 3] = 'x';
        t[4 * n - 1] = 'a';
        t[4 * n] = 'x';
        t[4 * n + 1] = 'a';
        check(s, t, longest_common_substring(s, t), 3);
    }
}
