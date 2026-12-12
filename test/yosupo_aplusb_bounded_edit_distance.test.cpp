#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../string/subsequence/bounded_edit_distance.cpp"

int full_distance(const string &a, const string &b) {
    int n = a.size(), m = b.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1));
    for (int i = 0; i <= n; ++i) dp[i][0] = i;
    for (int j = 0; j <= m; ++j) dp[0][j] = j;
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= m; ++j) {
            dp[i][j] = min({dp[i - 1][j] + 1, dp[i][j - 1] + 1,
                            dp[i - 1][j - 1] + (a[i - 1] != b[j - 1])});
        }
    }
    return dp[n][m];
}

int main() {
    assert(bounded_edit_distance("", "", 0) == 0);
    assert(bounded_edit_distance("abc", "abc", 0) == 0);
    assert(bounded_edit_distance("a", "b", 1) == 1);
    assert(bounded_edit_distance("abc", "a", 2) == 2);
    assert(bounded_edit_distance("kitten", "sitting", 2) == -1);
    assert(bounded_edit_distance("kitten", "sitting", 3) == 3);
    assert(bounded_edit_distance("", "abc", INT_MAX) == 3);
    assert(bounded_edit_distance("kitten", "sitting", INT_MAX) == 3);

    vector<string> words;
    for (int n = 0; n <= 6; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string s(n, '\0');
            for (int i = 0; i < n; ++i) if (mask >> i & 1) s[i] = char(255);
            words.push_back(s);
        }
    }
    for (const auto &a : words) for (const auto &b : words) {
        int d = full_distance(a, b);
        for (int k = 0; k <= 6; ++k) {
            assert(bounded_edit_distance(a, b, k) == (d <= k ? d : -1));
        }
    }
}
