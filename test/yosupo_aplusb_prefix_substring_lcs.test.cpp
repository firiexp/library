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
    for (int n : {63, 64, 65}) {
        string s(23, 'a'), t(n, 'a');
        for (char &c : s) c += rng() % 4;
        for (char &c : t) c += rng() % 4;
        check(s, t);
    }
}
