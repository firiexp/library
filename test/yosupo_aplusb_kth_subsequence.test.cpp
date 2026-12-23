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

void check_ranks(const string &s, mt19937_64 &rng) {
    using Count = unsigned __int128;
    const Count limit = Count(ULLONG_MAX) + 1;
    int n = s.size();
    vector<array<int, 256>> next(n + 1);
    vector<Count> ways(n + 1);
    next[n].fill(n);
    for (int i = n - 1; i >= 0; --i) {
        next[i] = next[i + 1];
        next[i][(unsigned char)s[i]] = i;
        for (int j : next[i]) {
            if (j < n) ways[i] = min(limit, ways[i] + 1 + ways[j + 1]);
        }
    }
    auto expected = [&](Count k) {
        string result;
        for (int i = 0; k < ways[i];) {
            for (int j : next[i]) {
                if (j == n) continue;
                if (k > ways[j + 1]) {
                    k -= ways[j + 1] + 1;
                    continue;
                }
                result += s[j];
                if (!k) return result;
                --k;
                i = j + 1;
                break;
            }
        }
        return result;
    };
    vector<unsigned long long> ranks{0, 1, 2, 7, 255, ULLONG_MAX, ULLONG_MAX - 1};
    if (ways[0] < limit) ranks.push_back(ways[0]);
    if (ways[0]) ranks.push_back(ways[0] - 1);
    for (int i = 0; i < 12; ++i) ranks.push_back(rng() % max(Count(1), ways[0]));
    for (auto k : ranks) assert(kth_subsequence(s, k) == expected(k));
}

int main() {
    mt19937_64 rng(171);
    for (int t = 0; t < 300; ++t) {
        string text;
        int runs = 1 + rng() % 90;
        for (int i = 0; i < runs; ++i) {
            char c = t % 3 == 0 ? char(rng()) : t % 3 == 1 ? char(255 - rng() % 3) : char(rng() % 6);
            text.append(1 + rng() % (t % 5 + 1), c);
        }
        check_ranks(text, rng);
    }
    string a(200000, char(0)), b(200000, char(255));
    unsigned long long total = (a.size() + 1ULL) * (b.size() + 1ULL) - 1;
    assert(kth_subsequence(a + b, a.size() - 1) == a);
    assert(kth_subsequence(a + b, a.size() + b.size() - 1) == a + b);
    assert(kth_subsequence(a + b, total - 1) == b);
    assert(kth_subsequence(b + a, total - 1) == b + a);
    assert(kth_subsequence(a + b, total).empty());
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
