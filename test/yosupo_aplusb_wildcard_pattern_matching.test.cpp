#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/pattern_matching/wildcard_pattern_matching.cpp"
#include "../string/pattern_matching/wildcard_pattern_matching.cpp"

void check(const string& s, const string& t, char wildcard = '*') {
    vector<int> expected;
    for (int i = 0; i + (int)t.size() <= (int)s.size(); ++i) {
        bool ok = true;
        for (int j = 0; j < (int)t.size(); ++j)
            ok &= s[i + j] == wildcard || t[j] == wildcard || s[i + j] == t[j];
        expected.push_back(ok);
    }
    auto original_s = s, original_t = t;
    assert(wildcard_pattern_matching(s, t, wildcard) == expected);
    assert(s == original_s && t == original_t);
    if (!t.empty() && t.size() <= s.size() && s.size() < 130) {
        vector<int> forced(expected.size(), 1);
        bool first = wildcard_pattern_matching_detail::filter_matches(s, t, wildcard, BoundedConvolution::internal::ntt1(), forced);
        assert(first == any_of(forced.begin(), forced.end(), [](int x) { return x; }));
        bool second = wildcard_pattern_matching_detail::filter_matches(s, t, wildcard, BoundedConvolution::internal::ntt2(), forced);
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
    check(string(179, 'z') + string(60488, 'g'), string(179, 'a') + string(60488, 'f'));
    string s = string(15351, '\xff') + "\xd5\x0e\x03\x02";
    string t(s.size(), '\0');
    assert((wildcard_pattern_matching(s, t) == vector<int>{0}));
    s = string(8, 'q') + s + string(8, 'q');
    vector<int> collision(17, 1);
    assert(wildcard_pattern_matching_detail::filter_matches(s, t, '*', BoundedConvolution::internal::ntt1(), collision));
    assert(collision[8] == 1);
    assert(!wildcard_pattern_matching_detail::filter_matches(s, t, '*', BoundedConvolution::internal::ntt2(), collision));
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
    assert(!wildcard_pattern_matching_detail::filter_matches(string(256, 'a'), string(128, 'a'), '*',
                                                            BoundedConvolution::internal::ntt1(), removed));
    assert(removed == vector<int>(129, 0));
}
