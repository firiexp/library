#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../string/palindrome/is_palindrome.cpp"
#include "../string/palindrome/is_palindrome.cpp"

struct Symbol {
    int value = 0;
    Symbol() = default;
    Symbol(const Symbol&) = delete;
    bool operator==(const Symbol& other) const { return value == other.value; }
};

bool brute_palindrome(string s, char wildcard) {
    auto pos = s.find(wildcard);
    if (pos == string::npos) {
        string reversed = s;
        reverse(reversed.begin(), reversed.end());
        return s == reversed;
    }
    for (char c : {'a', 'b'}) {
        s[pos] = c;
        if (brute_palindrome(s, wildcard)) return true;
    }
    return false;
}

void self_check() {
    assert(is_palindrome("aba"));
    assert(!is_palindrome("a?"));
    assert(is_palindrome("a?", '?'));
    assert(!is_palindrome("a?", '*'));
    assert(is_palindrome("?*", '*'));
    const string bytes = {'x', char(0xff), '\0', char(0xff), 'y'};
    string_view view = string_view(bytes).substr(1, 3);
    assert(is_palindrome(view));
    assert(!is_palindrome(view.substr(0, 2)));
    assert(is_palindrome(view.substr(0, 2), '\0'));

    vector<Symbol> symbols(3);
    symbols[1].value = 1;
    assert(is_palindrome(symbols));
    symbols[2].value = 2;
    assert(!is_palindrome(symbols));

    for (char wildcard : {'?', '*'}) {
        string alphabet = string("ab") + wildcard;
        int count = 1;
        for (int n = 0; n <= 8; ++n, count *= 3) {
            for (int code = 0; code < count; ++code) {
                string s(n, 'a');
                int x = code;
                for (char& c : s) {
                    c = alphabet[x % 3];
                    x /= 3;
                }
                bool expected = brute_palindrome(s, wildcard);
                assert(is_palindrome(s, wildcard) == expected);
                string reversed = s;
                reverse(reversed.begin(), reversed.end());
                assert(is_palindrome(s) == (s == reversed));
            }
        }
    }
}

int main() {
    self_check();
}
