#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../string/subsequence/edit_distance.cpp"

void check(const string &a, const string &b) {
    vector<int> row(b.size() + 1);
    iota(row.begin(), row.end(), 0);
    for (char c : a) {
        int prev = row[0];
        ++row[0];
        for (size_t j = 0; j < b.size(); ++j) {
            int cost = min({row[j] + 1, row[j + 1] + 1, prev + (c != b[j])});
            prev = row[j + 1];
            row[j + 1] = cost;
        }
    }
    int expected = row.back();
    assert(edit_distance(a, b) == expected);
    assert(edit_distance(b, a) == expected);
}

int main() {
    assert(edit_distance("kitten", "sitting") == 3);
    assert(edit_distance("ab", "ba") == 2);
    assert(edit_distance("a", "b") == 1);
    vector<string> words;
    for (int n = 0; n <= 6; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            string s(n, 0);
            for (int i = 0; i < n; ++i) if (mask >> i & 1) s[i] = char(255);
            words.push_back(s);
        }
    }
    for (const auto &a : words) for (const auto &b : words) check(a, b);

    mt19937 rng(20261219);
    auto random_string = [&](int n, int alphabet) {
        string s(n, 0);
        for (char &c : s) c = char(rng() % alphabet);
        return s;
    };
    vector<int> sizes{1, 2, 63, 64, 65, 127, 128, 129, 191, 192, 193, 256, 511};
    for (int n : sizes) {
        string s = random_string(n, 256);
        check(s, s);
        check(s, "x" + s + "y");
        for (int m : sizes) {
            check(s, random_string(m, 256));
            check(string(n, 0), string(m, char(255)));
        }
    }
    for (int t = 0; t < 1000; ++t) {
        int alphabet = 2 + rng() % 5;
        string a = random_string(rng() % 320, alphabet);
        string b = random_string(rng() % 320, alphabet);
        if (t % 2) {
            string padding = random_string(rng() % 100, 256);
            check(padding + a + padding, padding + b + padding);
        } else {
            check(a, b);
        }
    }
}
