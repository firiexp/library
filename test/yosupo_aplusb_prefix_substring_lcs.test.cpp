#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../string/subsequence/prefix_substring_lcs.cpp"

void check(const string &s, const string &t) {
    const PrefixSubstringLCS lcs(s, t);
    int m = s.size(), n = t.size();
    for (int b = 0; b <= n; ++b) {
        vector<vector<int>> dp(m + 1, vector<int>(n - b + 1));
        for (int a = 0; a <= m; ++a) {
            for (int k = 0; k <= n - b; ++k) {
                if (a > 0 && k > 0) {
                    if (s[a - 1] == t[b + k - 1]) dp[a][k] = dp[a - 1][k - 1] + 1;
                    else dp[a][k] = max(dp[a - 1][k], dp[a][k - 1]);
                }
                assert(lcs.query(a, b, b + k) == dp[a][k]);
            }
        }
    }
}

int brute(const string& s, const string& t, int a, int b, int c) {
    vector<int> dp(c - b + 1);
    for (int i = 0; i < a; ++i) {
        int prev = 0;
        for (int j = b; j < c; ++j) {
            int old = dp[j - b + 1];
            dp[j - b + 1] = s[i] == t[j] ? prev + 1 : max(old, dp[j - b]);
            prev = old;
        }
    }
    return dp.back();
}

int main() {
    vector<string> words{""};
    for (int n = 1; n <= 5; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string word(n, 'a');
            for (int i = 0; i < n; ++i) word[i] += (mask >> i) & 1;
            words.push_back(word);
        }
    }
    for (const string &s : words) {
        for (const string &t : words) check(s, t);
    }
    mt19937 rng(544);
    for (int n : {47, 48, 49, 63, 64, 65, 95, 96, 97}) {
        string s(69, 'a'), t(n, 'a');
        for (char &c : s) c += rng() % 4;
        for (char &c : t) c += rng() % 4;
        check(s, t);
    }
    check(string(65, 'a'), string(48, 'a'));
    check(string(70, 'a'), string(55, 'b'));
    for (int n : {1023, 1024, 1025, 32767, 32768, 65537}) {
        string s(67, 'a'), t(n, 'a');
        for (char& x : s) x += rng() % 13;
        for (char& x : t) x += rng() % 13;
        PrefixSubstringLCS lcs(s, t);
        for (int a : {0, 1, 3, 4, 5, 15, 16, 17, 31, 32, 33, 63, 64, 65, 67}) {
            for (int c : {1, 47, 48, 49, 95, 96, 97, n - 1, n}) {
                for (int b : {max(0, c - 51), c - 1, c}) {
                    assert(lcs.query(a, b, c) == brute(s, t, a, b, c));
                }
            }
            assert(lcs.query(a, 0, n) == brute(s, t, a, 0, n));
        }
        for (int i = 0; i < 500; ++i) {
            int a = rng() % (s.size() + 1), b = rng() % (n + 1);
            int c = min(n, b + int(rng() % 120));
            assert(lcs.query(a, b, c) == brute(s, t, a, b, c));
        }
    }
}
