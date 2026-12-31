#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/pattern_matching/wildcard_pattern_matching.cpp"
#include "../string/pattern_matching/wildcard_pattern_matching.cpp"

template<unsigned Mod>
inline bool correlate(const string &s, const string &p, char wild, vector<int> &res) {
    unsigned id[256];
    iota(id, id + 256, 0);
    return wildcard_pattern_matching_detail::filter_matches<Mod>(s, p, id, wild, res);
}

inline void check(const string& s, const string& t, char wildcard = '*') {
    vector<int> expected;
    for (int i = 0; i + (int)t.size() <= (int)s.size(); ++i) {
        bool ok = true;
        for (int j = 0; ok && j < (int)t.size(); ++j)
            ok = s[i + j] == wildcard || t[j] == wildcard || s[i + j] == t[j];
        expected.push_back(ok);
    }
    auto original_s = s, original_t = t;
    assert(wildcard_pattern_matching(s, t, wildcard) == expected);
    assert(s == original_s && t == original_t);
    if (!t.empty() && t.size() <= s.size() && s.size() < 130) {
        vector<int> forced(expected.size(), 1);
        bool first = correlate<998244353>(s, t, wildcard, forced);
        assert(first == any_of(forced.begin(), forced.end(), [](int x) { return x; }));
        bool second = correlate<1004535809>(s, t, wildcard, forced);
        assert(second == any_of(expected.begin(), expected.end(), [](int x) { return x; }));
        assert(forced == expected);
    }
}

int main() {
    vector<string> words{string()};
    for (int n = 1, total = 3; n <= 4; ++n, total *= 3) {
        for (int mask = 0; mask < total; ++mask) {
            int code = mask;
            string s(n, ' ');
            for (char& c : s) {
                c = "ab*"[code % 3];
                code /= 3;
            }
            words.push_back(s);
        }
    }
    for (const auto& s : words) for (const auto& t : words) check(s, t);
    mt19937 rng(124);
    for (int tc = 0; tc < 500; ++tc) {
        string s(rng() % 100, '\0'), t(rng() % 100, '\0');
        char wildcard = (char)rng();
        for (char& c : s) c = rng() % 4 ? (char)rng() : wildcard;
        for (char& c : t) c = rng() % 4 ? (char)rng() : wildcard;
        check(s, t, wildcard);
    }
    for (int n : {31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513}) {
        check(string(n, '\xff'), string(n / 2 + 1, '\0'));
        check(string(n, '\xff'), string(n / 2 + 1, '\xff'));
        check(string(n, '*'), string(n / 2 + 1, '\xff'));
        check(string(n, '\0'), string(1, '\0'), '\xff');
        check(string(n, '*'), string(n, '*'));
        for (int m : {1, n / 2, n}) {
            string s(n, '\0');
            for (char &c : s) c = (char)rng();
            string t = s.substr(n - m, m);
            for (char &c : t) if (rng() % 3 == 0) c = '*';
            check(s, t);
        }
    }
    for (int n : {128, 257, 4096}) {
        for (int small : {15, 16, 17}) for (int m : {small, n - small + 1}) {
            check(string(n, 'a'), string(m, 'a'));
            check(string(n, 'a'), string(m - 1, 'a') + 'b');
            check(string(n, '\0'), string(m, '\xff'), '\xff');
            check(string(n, '\xff'), string(m, '\0'), '\xff');
            string text(n, 'a'), pattern(m, 'a');
            text[n / 2] = pattern[m / 2] = '?';
            check(text, pattern, '?');
        }
    }
    for (int tc = 0; tc < 2500; ++tc) {
        int n = rng() % 513, m = rng() % 513;
        char wildcard = (char)rng();
        string text(n, '\0'), pattern(m, '\0');
        for (char& c : text) c = rng() % 4 ? (char)rng() : wildcard;
        for (char& c : pattern) c = rng() % 4 ? (char)rng() : wildcard;
        check(text, pattern, wildcard);
    }
    for (int period : {1, 2, 7, 31, 32, 33, 62, 63, 64, 65, 127}) {
        string unit(period, 0);
        for (char &c : unit) c = rng() % 3 ? char(253 + rng() % 3) : '?';
        for (int m : {64, 195, 384, 767}) {
            string text(1119, 0), pattern(m, 0);
            for (int i = 0; i < m; ++i) pattern[i] = unit[i % period];
            for (int i = 0; i < 1119; ++i) text[i] = unit[(i + 3) % period];
            check(text, pattern, '?');
            for (char &c : text) if (rng() % 7 == 0) c = '?';
            check(text, pattern, '?');
            for (char &c : pattern) if (rng() % 11 == 0) c = '?';
            check(text, pattern, '?');
        }
    }
    for (int period : {67, 251}) {
        int n = period == 67 ? 2048 : 60000;
        string text(n, 0), pattern(n / 2, 0);
        for (int i = 0; i < n; ++i) text[i] = rng() % 7 ? char(i % period) : char(255);
        for (int i = 0; i < n / 2; ++i) pattern[i] = rng() % 11 ? char((i + 53) % period) : char(255);
        check(text, pattern, char(255));
    }
    for (int trial = 0; trial < 70; ++trial) {
        int n = 512 + rng() % 500, m = 32 + rng() % 460;
        string text(n, '*'), pattern(m, '*');
        for (char &c : text) if (rng() % 4 == 0) c = char(rng() % 5);
        for (char &c : pattern) if (rng() % 4 == 0) c = char(rng() % 5);
        check(text, pattern);
        check(text, string(m, 0));
        check(string(n, 0), pattern);
    }
    check(string(179, 'z') + string(60488, 'g'), string(179, 'a') + string(60488, 'f'));
    string s = string(15351, '\xff') + "\xd5\x0e\x03\x02";
    string t(s.size(), '\0');
    assert((wildcard_pattern_matching(s, t) == vector<int>{0}));
    s = string(8, 'q') + s + string(8, 'q');
    vector<int> collision(17, 1);
    assert(correlate<998244353>(s, t, '*', collision));
    assert(collision[8] == 1);
    assert(!correlate<1004535809>(s, t, '*', collision));
    assert(collision == vector<int>(17, 0));
    assert(wildcard_pattern_matching(s, t) == collision);
    int limit = 1 << 21;
    string large(limit, 'a');
    large.back() = 'b';
    auto matches = wildcard_pattern_matching(large, string(limit - 16, 'a'));
    vector<int> prefix(17, 1);
    prefix.back() = 0;
    assert(matches == prefix);
    for (int position : {0, 64, 128}) {
        string text(256, 'b');
        text.replace(position, 128, string(128, 'a'));
        vector<int> expected(129);
        expected[position] = 1;
        assert(wildcard_pattern_matching(text, string(128, 'a')) == expected);
    }
    check(string(256, 'a'), string(128, 'b'));
    check(string(256, 'a'), string(128, 'a'));
    vector<int> removed(129);
    assert(!correlate<998244353>(string(256, 'a'), string(128, 'a'), '*', removed));
    assert(removed == vector<int>(129, 0));
}
