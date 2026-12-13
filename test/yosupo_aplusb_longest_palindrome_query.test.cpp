#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/palindrome/manacher.cpp"
#include "../string/palindrome/longest_palindrome_query.cpp"
#include "../string/palindrome/longest_palindrome_query.cpp"

void check(const string &s) {
    const LongestPalindromeQuery q(s);
    int n = s.size();
    for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
        int best = 0;
        for (int i = l; i < r; ++i) for (int j = i + 1; j <= r; ++j) {
            string part = s.substr(i, j - i);
            if (equal(part.begin(), part.end(), part.rbegin())) best = max(best, j - i);
        }
        assert(q.query(l, r) == best);
    }
}

int main() {
    check("abccba");
    check("racecar");
    check("xyzabbazy");
    for (int n = 0; n <= 9; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string s(n, 0);
            for (int i = 0; i < n; ++i)
                if (mask >> i & 1) s[i] = char(255);
            check(s);
        }
    }
    const int n = 200000;
    const LongestPalindromeQuery q(string(n, 'a'));
    assert(q.query(0, n) == n);
    assert(q.query(1, n - 2) == n - 3);
    assert(q.query(n, n) == 0);
}
