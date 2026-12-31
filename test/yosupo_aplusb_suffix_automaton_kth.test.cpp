#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/suffix/suffix_automaton.cpp"

template<int W>
inline void check(const string &s, const SuffixAutomaton<W> &sam) {
    set<string> substrings;
    for (int l = 0; l < (int)s.size(); ++l) {
        for (int r = l + 1; r <= (int)s.size(); ++r) substrings.insert(s.substr(l, r - l));
    }
    assert(sam.count_distinct_substrings() == (long long)substrings.size());
    assert(!sam.kth_substring(-1));
    assert(!sam.kth_substring(LLONG_MIN));
    assert(!sam.kth_substring(substrings.size()));
    assert(!sam.kth_substring(LLONG_MAX));
    auto verify = [&](long long k, const string &expected) {
        auto range = sam.kth_substring(k);
        assert(range);
        auto [l, r] = *range;
        assert(0 <= l && l < r && r <= (int)s.size());
        assert(s.substr(l, r - l) == expected);
        assert(sam.kth_substring(k) == range);
    };
    auto lo = substrings.begin();
    auto hi = substrings.rbegin();
    for (int i = 0; i < (int)substrings.size() / 2; ++i) {
        verify(substrings.size() - 1 - i, *hi++);
        verify(i, *lo++);
    }
    long long k = 0;
    for (const auto &expected : substrings) verify(k++, expected);
}

int main() {
    SuffixAutomaton<1> single(string(200000, 'a'));
    auto middle = single.kth_substring(99999);
    assert(middle && middle->second - middle->first == 100000);
    for (char c : {'a', 'b'}) {
        int n = 100000;
        string text(n - 1, c);
        text += c == 'a' ? 'b' : 'a';
        SuffixAutomaton<2> index(text);
        assert(index.count_distinct_substrings() == 2 * n - 1);
        for (int i = 0; i < 2 * n - 1; ++i) {
            int k = i % 2 ? i / 2 : 2 * n - 2 - i / 2;
            auto range = index.kth_substring(k);
            assert(range);
            auto [l, r] = *range;
            bool suffix = c == 'a' ? k >= n - 1 : k % 2 == 0;
            int length = c == 'a' ? min(k + 1, 2 * n - 1 - k) : k / 2 + 1;
            assert(0 <= l && r <= n && r - l == length && (r == n) == suffix);
        }
    }
    SuffixAutomaton<3> partial(string("abacaba"));
    auto first = partial.kth_substring(0);
    auto copy = partial;
    partial.add('b');
    check("abacabab", partial);
    check("abacaba", copy);
    assert(first == copy.kth_substring(0));
    for (string block : {"ab", "aab", "abcab", "ababac", "abbabab"}) {
        SuffixAutomaton<3> periodic;
        string text;
        for (char c : block + block + block + "c") {
            periodic.add(c);
            text += c;
            check(text, periodic);
        }
    }
    for (int n = 0; n <= 9; ++n) for (int mask = 0; mask < (1 << n); ++mask) {
        string s(n, 'a');
        for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1;
        SuffixAutomaton<2> sam(s);
        check(s, sam);
        sam.build(string());
        check(s, sam);
        sam.add('b');
        s += 'b';
        check(s, sam);
        auto copy = sam;
        copy.build(string("aba"));
        check(s + "aba", copy);
        check(s, sam);
    }
    mt19937 rng(233);
    for (int tc = 0; tc < 300; ++tc) {
        SuffixAutomaton<3> sam;
        string s;
        for (int step = 0; step < 15; ++step) {
            check(s, sam);
            char c = 'a' + rng() % 3;
            sam.add(c);
            s += c;
        }
        check(s, sam);
    }
    for (int tc = 0; tc < 150; ++tc) {
        string text(rng() % 32, 'a');
        for (char &c : text) c += rng() % (tc % 2 ? 5 : 26);
        SuffixAutomaton<26> sam(text);
        check(text, sam);
        sam.add('a');
        check(text + 'a', sam);
    }
    string s(100000, 'a');
    for (char &c : s) c += rng() % 3;
    SuffixAutomaton<3> sam(s);
    long long total = sam.count_distinct_substrings();
    assert(total > INT_MAX);
    assert(sam.kth_substring(0));
    assert(sam.kth_substring(total - 1));
    assert(!sam.kth_substring(total));
}
