#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/pattern_matching/kmp.cpp"

inline vector<long long> naive(const string &text, const string &pattern) {
    vector<long long> result;
    for (size_t i = 0; i + pattern.size() <= text.size(); ++i) {
        if (text.compare(i, pattern.size(), pattern) == 0) result.push_back(i);
    }
    return result;
}

inline void check(const string &text, const string &pattern, mt19937 &rng) {
    auto expected = naive(text, pattern);
    auto single = kmp_search(text, pattern);
    assert(vector<long long>(single.begin(), single.end()) == expected);
    KMPMatcher matcher(pattern);
    for (int repeat = 0; repeat < 3; ++repeat) {
        vector<long long> result;
        auto emit = [&](long long pos) { result.push_back(pos); };
        matcher.scan("", emit);
        matcher.scan("", emit);
        size_t offset = 0;
        while (offset < text.size()) {
            size_t length = min(text.size() - offset, size_t(rng() % 9 + 1));
            matcher.scan(string_view(text).substr(offset, length), emit);
            matcher.scan("", emit);
            offset += length;
        }
        matcher.scan("", emit);
        assert(result == expected);
        matcher.reset();
    }
    string other = pattern + text + pattern;
    vector<long long> result;
    matcher.scan(other, [&](long long pos) { result.push_back(pos); });
    assert(result == naive(other, pattern));
}

template<class T>
inline void check_sequence(const vector<T> &text, vector<T> pattern, mt19937 &rng) {
    vector<int> expected;
    for (size_t i = 0; i + pattern.size() <= text.size(); ++i) {
        if (equal(pattern.begin(), pattern.end(), text.begin() + i)) expected.push_back(i);
    }
    assert(kmp_search(text, pattern) == expected);
    KMPMatcher matcher(pattern);
    pattern.clear();
    for (int repeat = 0; repeat < 2; ++repeat) {
        vector<long long> result;
        auto emit = [&](long long p) { result.push_back(p); };
        matcher.scan(vector<T>{}, emit);
        size_t offset = 0;
        while (offset < text.size()) {
            size_t length = min(text.size() - offset, size_t(rng() % 7 + 1));
            if (rng() % 2) matcher.scan(text.begin() + offset, text.begin() + offset + length, emit);
            else matcher.scan(vector<T>(text.begin() + offset, text.begin() + offset + length), emit);
            offset += length;
            matcher.scan(text.end(), text.end(), emit);
        }
        assert(result == vector<long long>(expected.begin(), expected.end()));
        matcher.reset();
    }
}

struct Token {
    int value;
    bool operator==(const Token &other) const { return value == other.value; }
};

inline vector<int> naive_table(const string &s) {
    vector<int> t(s.size() + 1);
    t[0] = -1;
    for (size_t i = 1; i <= s.size(); ++i) {
        for (size_t k = i - 1; k; --k) {
            if (s.compare(0, k, s, i - k, k) == 0) {
                t[i] = int(k);
                break;
            }
        }
    }
    return t;
}

inline void check_chunks(const string &text, const string &p) {
    string_view s(text);
    vector<char> a(text.begin(), text.end()), b(p.begin(), p.end());
    auto expected = naive(text, p);
    vector<int> hits(expected.begin(), expected.end());
    assert(kmp_table(p) == naive_table(p));
    assert(kmp_table(b) == kmp_table(p));
    assert(kmp_search(s, p) == hits);
    assert(kmp_search(a, b) == hits);
    KMPMatcher matcher(p);
    for (size_t w : {1, 15, 32, 63, 64, 127, 128, 129, 257, 512, 4096}) {
        vector<long long> got;
        auto emit = [&](long long pos) { got.push_back(pos); };
        matcher.reset();
        for (size_t i = 0; i < s.size(); i += w) {
            matcher.scan(s.substr(i, w), emit);
            matcher.scan(string_view{}, emit);
        }
        assert(got == expected);
    }
    if (!p.empty() && !expected.empty()) {
        matcher.reset();
        vector<long long> got;
        try {
            matcher.scan(s, [&](long long pos) {
                got.push_back(pos);
                throw 0;
            });
            assert(false);
        } catch (int) {
            matcher.scan(s.substr(expected.front() + p.size()), [&](long long pos) { got.push_back(pos); });
        }
        assert(got == expected);
    }
}

inline void check_boundaries(mt19937 &rng) {
    for (string p : {"abbab", "abababa", "aaabbaab", "aabbaabbab", "aaaabaabaababba"}) {
        for (size_t cut = 1; cut < p.size(); ++cut) {
            string prefix(128 - cut, 'x');
            check_chunks(prefix + p + p + string(300, 'a') + p + p, p);
            prefix += p.substr(0, cut);
            check_chunks(prefix + 'b' + p + p + string(300, 'a') + p, p);
        }
    }
    for (int width : {1, 2, 3, 7, 32, 41, 72}) {
        string text(1600, 'a');
        for (int i = 0; i < int(text.size()); i += width) text[i] = '\0';
        for (int m : {33, 48, 99}) {
            auto p = text.substr(0, m);
            auto s = text;
            s[873] = 'x';
            check_chunks(s, p);
            s.insert(875, 1, 'b');
            s.back() = 'x';
            check_chunks(s, p);
            p.back() = 'y';
            check_chunks(s, p);
        }
    }
    for (int n : {4, 16, 31, 32, 119}) {
        string head(n, 'a');
        auto p = head + 'b' + head + head + 'c';
        assert(kmp_table(p) == naive_table(p));
    }
    for (int m : {0, 1, 2, 3, 4, 15, 16, 17, 31, 32, 33, 47, 48, 63, 64, 65, 127, 128, 129, 255, 256}) {
        string p(m, '\0');
        for (auto &c : p) c = char(rng() % 3 + 126);
        for (int extra : {0, 31, 32, 62, 63, 64, 94, 95, 96, 127, 128, 129, 511, 2048}) {
            string s(m + extra, '\0');
            if (s.empty()) continue;
            for (auto &c : s) c = char(rng() % 3 + 126);
            s.replace(extra, m, p);
            if (extra >= m + 126) s.replace(126, m, p);
            check_chunks(s, p);
        }
        string repeated(2087, 'a');
        for (int i = 0; i < int(repeated.size()); ++i) repeated[i] = char(i % 3);
        check_chunks(repeated, repeated.substr(0, m));
        repeated[1871] = char(255);
        check_chunks(repeated, repeated.substr(0, m));
        check_chunks(string(1027, 'a'), string(m, 'a'));
        for (int extra : {62, 63, 64, 95, 127, 256}) {
            string text(m + extra, 'a');
            text.back() = 'b';
            check_chunks(text, string(m, 'a'));
        }
        if (m) {
            p.assign(m, 'a');
            p.back() = 'b';
            string s(513, 'a');
            s += 'b';
            check_chunks(s, p);
        }
    }
    for (int m : {2, 15, 16, 17, 31, 32, 63, 64, 65, 201}) {
        string p(m - 1, 'a');
        p += 'b';
        KMPMatcher matcher(p);
        for (int tail : {0, 1, m / 2, m - 1}) {
            matcher.reset();
            string s(1024 - tail, 'z');
            s += string(tail, 'a');
            vector<long long> got;
            auto emit = [&](long long x) { got.push_back(x); };
            matcher.scan(s, emit);
            matcher.scan(string_view(), emit);
            assert(got.empty());
            auto copy = matcher;
            string rest = p.substr(tail) + string(256, 'a') + 'b';
            matcher.scan(rest.begin(), rest.end(), emit);
            assert(got == naive(s + rest, p));
            got.clear();
            copy.scan(rest, emit);
            assert(got == naive(s + rest, p));
        }
    }
    mt19937 bits(7122);
    for (int n : {8191, 8192, 8193}) {
        string p(n, '\0');
        for (char &c : p) c = bits() & 1 ? char(255) : char(0);
        for (int len : {30, 31, 32, 62, 63, 64}) {
            string q = p;
            q[90] = 'x';
            q.replace(91, len, p, 0, len);
            auto t = kmp_table(vector<int>(q.begin(), q.end()));
            assert(t[91 + len] == len);
            assert(kmp_table(q) == t);
            assert(kmp_table(string_view(q)) == t);
            assert(kmp_table(vector<char>(q.begin(), q.end())) == t);
        }
    }
    for (int n : {15, 16, 17, 31, 32, 33, 47, 48, 49, 63, 64, 65, 95, 96, 97, 257, 512}) {
        string s(n, 'a');
        s[0] = s.back() = '\0';
        assert(kmp_table(s) == naive_table(s));
        for (int i = 0; i < n; ++i) s[i] = char(i % 3);
        assert(kmp_table(s) == naive_table(s));
        s.back() = 'x';
        assert(kmp_table(s) == naive_table(s));
    }
}

int main() {
    mt19937 rng(230);
    check_boundaries(rng);
    vector<string> fixed = {"", "a", "aaaaaaa", "aba", "ababa", "abababab", "ababcababa"};
    fixed.emplace_back("\0\x80\xff\0\x80\xff", 6);
    fixed.emplace_back("\x80\xff\0", 3);
    for (const auto &text : fixed) for (const auto &pattern : fixed) check(text, pattern, rng);
    for (int tc = 0; tc < 10000; ++tc) {
        string text(rng() % 80, 'a'), pattern(rng() % 15, 'a');
        const string alphabet("ab\0\x80\xff", 5);
        for (char &c : text) c = alphabet[rng() % alphabet.size()];
        for (char &c : pattern) c = alphabet[rng() % alphabet.size()];
        check(text, pattern, rng);
    }
    KMPMatcher owned(string("aba"));
    long long matches = 0;
    owned.scan("ab", [&](long long) { ++matches; });
    auto copy = owned;
    owned.scan("a", [&](long long pos) { assert(pos == 0); ++matches; });
    copy.scan("aba", [&](long long) { ++matches; });
    assert(matches == 3);
    assert(kmp_search("ababa", "aba") == vector<int>({0, 2}));
    assert(kmp_search(string("ababa"), "aba") == vector<int>({0, 2}));
    assert(kmp_search("ababa", string("aba")) == vector<int>({0, 2}));
    assert(kmp_table("aba") == vector<int>({-1, 0, 0, 1}));
    KMPMatcher literal("aba");
    KMPMatcher viewed(string_view("aba"));
    vector<long long> values = {numeric_limits<long long>::min(), -1, 0, 256, numeric_limits<long long>::max()};
    for (int tc = 0; tc < 3000; ++tc) {
        vector<long long> text(rng() % 80), pattern(rng() % 12);
        for (auto &v : text) v = values[rng() % values.size()];
        for (auto &v : pattern) v = values[rng() % values.size()];
        check_sequence(text, pattern, rng);
        if (!text.empty()) {
            size_t l = rng() % text.size(), r = l + rng() % (text.size() - l + 1);
            check_sequence(text, vector<long long>(text.begin() + l, text.begin() + r), rng);
        }
    }
    vector<int> integers(1000);
    iota(integers.begin(), integers.end(), -500);
    check_sequence(integers, vector<int>(integers.begin() + 256, integers.end()), rng);
    check_sequence(vector<int>{1, -2, 1, -2, 1}, vector<int>{1, -2, 1}, rng);
    check_sequence(vector<Token>{{1}, {2}, {1}, {2}, {1}}, vector<Token>{{1}, {2}, {1}}, rng);
    check_sequence(vector<string>{"cat", "dog", "cat"}, vector<string>{"cat"}, rng);
    check_sequence(vector<bool>{true, true, false, true, false}, vector<bool>{true, false}, rng);
#ifdef __SIZEOF_INT128__
    __int128 hi = __int128(1) << 90;
    check_sequence(vector<__int128>{7, hi, -hi, 7, hi, -hi}, vector<__int128>{7, hi, -hi}, rng);
#endif
    deque<int> letters{0, 1, 0, 1, 0};
    assert(kmp_search(letters, vector<long long>{0, 1, 0}) == vector<int>({0, 2}));
    assert(kmp_table(letters) == vector<int>({-1, 0, 0, 1, 2, 3}));
    list<int> streamed = {1, 2, 1, 2, 1};
    KMPMatcher integer_owned(vector<int>{1, 2, 1});
    vector<long long> result;
    integer_owned.scan(streamed.begin(), streamed.end(), [&](long long p) { result.push_back(p); });
    assert(result == vector<long long>({0, 2}));
}
