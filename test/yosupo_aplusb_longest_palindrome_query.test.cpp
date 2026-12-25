#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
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

void check_large(const string &s, mt19937 &rng) {
    int n = s.size();
    const LongestPalindromeQuery query(s);
    if (n <= 512) {
        vector<int> dp(n + 1);
        for (int l = n - 1; l >= 0; --l) {
            int inside = 0;
            for (int r = l + 1; r <= n; ++r) {
                int next = dp[r];
                bool palindrome = s[l] == s[r - 1] && (r == l + 1 || inside == r - l - 2);
                dp[r] = palindrome ? r - l : max(dp[r - 1], dp[r]);
                assert(query.query(l, r) == dp[r]);
                inside = next;
            }
        }
        return;
    }
    vector<int> odd(n), even(n);
    for (int i = 0; i < n; ++i) {
        int d = 0;
        while (i >= d && i + d < n && s[i - d] == s[i + d]) ++d;
        odd[i] = d;
        d = 0;
        while (i > d && i + d < n && s[i - d - 1] == s[i + d]) ++d;
        even[i] = d;
    }
    for (int t = 0; t < 800; ++t) {
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (r < l) swap(l, r);
        if (t % 5 == 0) r = n;
        if (t % 4 == 0) r = min(n, l + t % 67);
        int best = 0;
        for (int i = l; i < r; ++i) {
            int a = min({odd[i], i - l + 1, r - i});
            int b = min({even[i], i - l, r - i});
            best = max({best, 2 * a - 1, 2 * b});
        }
        assert(query.query(l, r) == best);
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
    mt19937 rng(735);
    for (int m : {15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 512, 1023, 1025, 4097}) {
        for (int kind = 0; kind < 6; ++kind) {
            string s(m, 'a');
            for (int i = 0; i < m; ++i) {
                if (kind == 1) s[i] += i & 1;
                if (kind == 2) s[i] += (i / 31) % 3;
                if (kind == 3) s[i] = char(rng() & 255);
                if (kind == 4) s[i] += rng() % 2;
                if (kind == 5) s[i] += __builtin_ctz(i + 1);
            }
            check_large(s, rng);
        }
    }
    const int n = 200000;
    const LongestPalindromeQuery q(string(n, 'a'));
    assert(q.query(0, n) == n);
    assert(q.query(1, n - 2) == n - 3);
    assert(q.query(n, n) == 0);
}
