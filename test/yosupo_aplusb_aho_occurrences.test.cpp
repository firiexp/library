#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/trie/ahocorasick.cpp"
#include "../string/trie/ahocorasick_links.cpp"

inline vector<string> words(int max_length) {
    vector<string> result;
    for (int n = 0, count = 1; n <= max_length; ++n, count *= 3) {
        for (int mask = 0; mask < count; ++mask) {
            string s(n, 'a');
            int x = mask;
            for (char &c : s) c += x % 3, x /= 3;
            result.push_back(s);
        }
    }
    return result;
}

inline void check(vector<string> patterns, const vector<string> &texts) {
    AhoCorasick<3, 'a'> aho;
    vector<int> terminal;
    for (auto &s : patterns) terminal.push_back(aho.add(s));
    aho.build();
    auto before = aho.v;
    auto order = aho.ord;
    vector<array<int, 3>> to(before.size());
    for (int i = 0; i < (int)before.size(); ++i) {
        for (int c = 0; c < 3; ++c) to[i][c] = aho.next(i, char('a' + c));
    }
    const auto &automaton = aho;
    for (const auto &text : texts) {
        auto counts = automaton.occurrence_counts(text);
        assert(counts.size() == before.size());
        assert(counts[0] == (long long)text.size() + 1);
        for (int i = 0; i < (int)patterns.size(); ++i) {
            long long expected = 0;
            const auto &s = patterns[i];
            for (int l = 0; l + s.size() <= text.size(); ++l)
                expected += text.compare(l, s.size(), s) == 0;
            assert(counts[terminal[i]] == expected);
        }
    }
    assert(aho.ord == order && aho.v.size() == before.size());
    for (int i = 0; i < (int)before.size(); ++i) {
        for (int c = 0; c < 3; ++c) assert(aho.next(i, char('a' + c)) == to[i][c]);
        assert(aho.v[i].fail == before[i].fail && aho.v[i].val == before[i].val);
    }
}

template<int W, int start>
inline void check_links(const vector<string> &patterns) {
    AhoCorasick<W, start> full;
    AhoCorasickLinks<W, start> links;
    vector<array<int, W>> to(1);
    vector<int> parent{-1}, depth{0};
    links.reserve(3);
    for (const string &s : patterns) {
        int v = 0;
        for (unsigned char c : s) {
            int &y = to[v][c - start];
            if (y) v = y;
            else {
                parent.push_back(v);
                depth.push_back(depth[v] + 1);
                v = y = int(to.size());
                to.emplace_back();
            }
        }
        int p = full.add(s.substr(0, s.size() / 2));
        int a = full.add(s.substr(s.size() / 2), p), b = links.add(s);
        assert(a == v && b == v);
    }
    int n = to.size();
    assert(links.size() == n && int(full.v.size()) == n);
    vector<int> failure(n, -1), queue{0};
    for (int i = 0; i < n; ++i) {
        int x = queue[i];
        for (int c = 0; c < W; ++c) {
            int f = x ? to[failure[x]][c] : 0;
            int &y = to[x][c];
            if (!y) y = f;
            else {
                failure[y] = f;
                queue.push_back(y);
            }
        }
        assert(full.v[i].val == 0);
        full.v[i].val = n - i;
    }
    full.build();
    links.build();
    for (const auto *order : {&links.order(), &as_const(full.ord)}) {
        assert((int)order->size() == n);
        vector<bool> seen(n);
        int last = 0;
        for (int x : *order) {
            assert(0 <= x && x < n && !seen[x] && last <= depth[x]);
            seen[x] = true;
            last = depth[x];
        }
    }
    for (int x = 0; x < n; ++x) {
        assert(links.parent(x) == parent[x]);
        assert(links.fail(x) == failure[x] && full.v[x].fail == failure[x]);
        assert(full.v[x].val == n - x);
        for (int c = 0; c < W; ++c) assert(full.next(x, char(start + c)) == to[x][c]);
    }
}

inline void link_tests() {
    check_links<26, 'a'>({});
    check_links<1, 255>({"", "", string(1, char(255)), string(10000, char(255))});
    check_links<16, 240>({string(1, char(240)), string(3, char(255)), ""});
    check_links<17, 'a'>({"", "a", "a", "aa", "aaa", "qa", "qq"});
    check_links<26, 'a'>({string(100000, 'a') + 'b', "b", string(50000, 'a') + 'c'});
    vector<string> patterns{string(11000, 'z')};
    for (int i = 0; i < 16384; ++i) {
        string s(14, 'a');
        for (int j = 0; j < 14; ++j) s[j] += (unsigned(i) >> j) & 1;
        patterns.push_back(s);
    }
    check_links<26, 'a'>(patterns);
    vector<string> delayed{"b" + string(8000, 'a'), string(8000, 'a'), "aab", "aba", "baa"};
    for (int i = 0; i < 26; ++i) delayed.push_back(string(8010, 'z') + char('a' + i) + 'z');
    check_links<26, 'a'>(delayed);
    mt19937 rng(801);
    shuffle(patterns.begin(), patterns.end(), rng);
    check_links<26, 'a'>(patterns);
    patterns.clear();
    for (int c = 0; c < 256; ++c) patterns.emplace_back(1, char(c));
    for (int i = 0; i < 1500; ++i) {
        string s(rng() % 13, 0);
        for (char &c : s) c = char(rng() % 256);
        patterns.push_back(s);
    }
    for (int i = 0; i < 256; ++i) patterns.push_back(string(2000, char(255)) + char(i));
    check_links<256, 0>(patterns);
    check_links<5, 'a'>({string(100000, 'c'), "cee", "ed", "cc", "cccced", ""});
    for (int i = 0; i < 8; ++i) {
        vector<string> large{string(12000, 'a') + 'b'};
        for (int j = 0; j < 2500; ++j) {
            string s(rng() % 15, 'a');
            for (char &c : s) c += rng() % (i + 2);
            large.push_back(s);
        }
        check_links<26, 'a'>(large);
    }
}

int main() {
    link_tests();
    auto patterns = words(4);
    patterns.push_back("");
    patterns.push_back("aa");
    auto texts = words(7);
    check(patterns, texts);
    check({}, texts);
    mt19937 rng(88);
    for (int tc = 0; tc < 200; ++tc) {
        shuffle(patterns.begin(), patterns.end(), rng);
        vector<string> subset(patterns.begin(), patterns.begin() + rng() % patterns.size());
        check(subset, {"", "aaaaaaa", "abcabc", "bacabca", texts[rng() % texts.size()]});
    }
}
