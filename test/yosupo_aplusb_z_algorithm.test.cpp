#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/pattern_matching/z_algorithm.cpp"
#include "../string/pattern_matching/z_algorithm.cpp"

template<class Sequence>
vector<int> naive_match(const Sequence& text, const Sequence& pattern) {
    vector<int> expected(text.size());
    for (int i = 0; i < (int)text.size(); ++i) {
        int& h = expected[i];
        while (h < (int)pattern.size() && i + h < (int)text.size() && pattern[h] == text[i + h]) ++h;
    }
    return expected;
}

template<class Sequence>
void check(const Sequence& text, const Sequence& pattern) {
    auto p = pattern, t = text;
    assert(z_match(text, pattern) == naive_match(text, pattern));
    assert(pattern == p && text == t);
}

template<class T>
void check_z(const vector<T>& s) {
    assert(z_algorithm(s) == naive_match(s, s));
}

struct Value {
    int x;
    inline static int comparisons = 0;
    bool operator==(const Value& other) const {
        ++comparisons;
        return x == other.x;
    }
};

int main() {
    assert(z_match("ababa", "aba") == vector<int>({3, 0, 3, 0, 1}));
    assert(z_match("aba", "ababa") == vector<int>({3, 0, 1}));
    assert(z_match("abc", "") == vector<int>({0, 0, 0}));
    assert(z_match("", "abc").empty());
    string bytes_with_guards{'!', char(255), '\0', char(128), char(255), '\0', char(128), '?'};
    string_view text = string_view(bytes_with_guards).substr(1, 6);
    string_view pattern = text.substr(0, 3);
    check(text, pattern);
    assert(z_algorithm(text) == naive_match(text, text));
    check(vector<unsigned char>(text.begin(), text.end()),
          vector<unsigned char>(pattern.begin(), pattern.end()));
    vector<string> words;
    for (int n = 0; n <= 5; ++n) for (int mask = 0; mask < (1 << n); ++mask) {
        string s(n, '\0');
        for (int i = 0; i < n; ++i) s[i] = mask >> i & 1 ? char(255) : char(0);
        words.push_back(s);
        assert(z_algorithm(s) == z_match(s, s));
        check_z(vector<int>(s.begin(), s.end()));
    }
    for (const auto& p : words) for (const auto& t : words) check(t, p);
    string bytes;
    for (int c = 0; c < 256; ++c) bytes.push_back(char(c));
    check(bytes + bytes, bytes);
    check(string("ababababababac"), string("abababac"));
    check(string(2000, 'a'), string(1000, 'a'));
    check(vector<int>{INT_MAX, INT_MIN, INT_MAX, INT_MIN}, vector<int>{INT_MIN, INT_MAX, INT_MIN});
    const vector<Value> values{{1}, {2}, {1}, {2}, {1}};
    check(values, vector<Value>{{1}, {2}, {1}});
    check_z(values);
    mt19937 rng(280);
    for (int tc = 0; tc < 5000; ++tc) {
        vector<int> p(rng() % 100), t(rng() % 100);
        for (auto* s : {&p, &t}) for (int& x : *s) x = tc % 2 ? (int)rng() : (int)(rng() % 3);
        check(t, p);
        check_z(p);
    }
    vector<Value> p(100000, {1}), t(200000, {1});
    p.back().x = 2;
    Value::comparisons = 0;
    auto result = z_match(t, p);
    assert(Value::comparisons < 4 * (int)(p.size() + t.size()));
    for (int i = 0; i < (int)t.size(); ++i) assert(result[i] == min((int)p.size() - 1, (int)t.size() - i));
}
