#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/trie/ahocorasick.cpp"
#include "../string/trie/ahocorasick_links.cpp"

vector<string> words(int max_length) {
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

void check(vector<string> patterns, const vector<string> &texts) {
    AhoCorasick<3, 'a'> aho;
    vector<int> terminal;
    for (auto &s : patterns) terminal.push_back(aho.add(s));
    aho.build();
    auto before = aho.v;
    auto order = aho.ord;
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
        assert(aho.v[i].to == before[i].to);
        assert(aho.v[i].fail == before[i].fail && aho.v[i].val == before[i].val);
    }
}

template<int W, int start>
void check_links(const vector<string> &patterns) {
    constexpr int low = CHAR_MIN < 0 && start >= 128 ? start - 256 : W == 256 ? CHAR_MIN : start;
    AhoCorasick<W, low> full;
    AhoCorasickLinks<W, start> links;
    links.reserve(3);
    for (const string &s : patterns) {
        int a = full.add(s), b = links.add(s);
        assert(a == b);
    }
    assert(int(full.v.size()) == links.size());
    int n = full.v.size();
    vector<int> parent(n, -1), depth(n);
    for (int i = 0; i < n; ++i) {
        for (int y : full.v[i].to) if (y) {
            parent[y] = i;
            depth[y] = depth[i] + 1;
        }
    }
    full.build();
    links.build();
    assert((int)links.order().size() == n);
    vector<bool> seen(n);
    int last = 0;
    for (int x : links.order()) {
        assert(!seen[x] && last <= depth[x]);
        seen[x] = true;
        last = depth[x];
        assert(links.parent(x) == parent[x]);
        assert(links.fail(x) == full.v[x].fail);
        if (x) assert(seen[links.fail(x)] && depth[links.fail(x)] < depth[x]);
    }
}

void link_tests() {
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
    check_links<256, 0>(patterns);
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
