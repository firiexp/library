#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/suffix/longest_common_substring.cpp"
#include "../string/suffix/longest_common_substring_pair.cpp"

int naive(string_view s, string_view t) {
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
void check(string_view s, string_view t, Match match, int length) {
    auto [a, b, c, d] = match;
    assert(0 <= a && a <= b && b <= (int)s.size());
    assert(0 <= c && c <= d && d <= (int)t.size());
    assert(b - a == length && d - c == length);
    assert(s.substr(a, length) == t.substr(c, length));
    if (!length) assert(!a && !c);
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
}
