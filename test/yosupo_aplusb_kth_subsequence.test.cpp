#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/subsequence/kth_subsequence.cpp"
#include "../string/subsequence/kth_subsequence.cpp"

void check(const string& s) {
    set<string> expected;
    for (int mask = 1; mask < (1 << s.size()); ++mask) {
        string t;
        for (int i = 0; i < (int)s.size(); ++i)
            if (mask >> i & 1) t += s[i];
        expected.insert(t);
    }
    unsigned long long k = 0;
    for (const string& t : expected) {
        assert(kth_subsequence(s, k) == t);
        ++k;
    }
    assert(kth_subsequence(s, k).empty());
    assert(kth_subsequence(s, ULLONG_MAX).empty());
}

int main() {
    check("aba");
    check({char(255), 0, 42, char(128), 0, char(255), 42});
    string bytes;
    for (int i = 255; i >= 0; --i) bytes += char(i);
    for (int i = 0; i < 64; ++i)
        assert(kth_subsequence(bytes, (1ULL << i) - 1) == string(1, char(i)));
    assert(kth_subsequence(bytes, ULLONG_MAX) == string(1, char(64)));
    reverse(bytes.begin(), bytes.end());
    assert(kth_subsequence(bytes, 255) == bytes);
    check("aaaaa");
    for (int n = 0; n <= 9; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string s(n, 0);
            for (int i = 0; i < n; ++i)
                if (mask >> i & 1) s[i] = char(255);
            check(s);
        }
    }
    string s;
    for (int i = 0; i < 64; ++i) s += char(i);
    assert(kth_subsequence(s, ULLONG_MAX - 1) == s.substr(63));
    assert(kth_subsequence(s, ULLONG_MAX).empty());
    s += char(64);
    assert(kth_subsequence(s, ULLONG_MAX - 1) == s.substr(0, 1) + s.substr(63));
    assert(kth_subsequence(s, ULLONG_MAX) == s.substr(0, 1) + s.substr(64));
    s += char(65);
    assert(kth_subsequence(s, ULLONG_MAX) == s.substr(0, 2) + s.substr(64));
    assert(kth_subsequence(string(1, 0) + s, ULLONG_MAX) == string(1, 0) + s.substr(0, 2) + s[64]);
}
