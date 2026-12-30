#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/suffix/suffix_automaton.cpp"

template<int W>
inline void check_distinct(const string &s, const SuffixAutomaton<W> &sam) {
    set<string> expected;
    for (int l = 0; l < (int)s.size(); ++l)
        for (int r = l + 1; r <= (int)s.size(); ++r)
            expected.insert(s.substr(l, r - l));
    long long total = 0;
    for (int v = 1; v < (int)sam.nodes.size(); ++v)
        total += sam.nodes[v].len - sam.nodes[sam.nodes[v].link].len;
    assert(sam.count_distinct_substrings() == (long long)expected.size());
    assert(sam.count_distinct_substrings() == total);
}

inline void check(const string &s, const SuffixAutomaton<2> &sam) {
    check_distinct(s, sam);
    auto before = sam;
    auto counts = sam.substring_occurrences();
    assert(counts == sam.substring_occurrences());
    assert(counts.size() == before.nodes.size());
    assert(counts[0] == (int)s.size());
    vector<bool> visited(counts.size());
    auto check_positions = [&](string_view pattern) {
        vector<int> expected, result;
        for (size_t i = 0; i + pattern.size() <= s.size(); ++i)
            if (string_view(s).substr(i, pattern.size()) == pattern) expected.push_back(i);
        sam.for_each_occurrence(pattern, [&](int i) { result.push_back(i); });
        sort(result.begin(), result.end());
        assert(result == expected);
        return result.size();
    };
    check_positions("");
    check_positions("c");
    check_positions("ac");
    check_positions(string_view("\0", 1));
    check_positions(string_view("\xff", 1));
    check_positions(s + 'a');
    for (int l = 0; l < (int)s.size(); ++l) {
        int v = 0;
        for (int r = l; r < (int)s.size(); ++r) {
            v = sam.next(v, s[r] - 'a');
            assert(v > 0);
            int expected = 0;
            for (int start = 0; start + r - l < (int)s.size(); ++start)
                expected += s.compare(start, r - l + 1, s, l, r - l + 1) == 0;
            assert(counts[v] == expected);
            assert(check_positions(string_view(s).substr(l, r - l + 1)) == size_t(counts[v]));
            visited[v] = true;
        }
    }
    for (int v = 0; v < (int)before.nodes.size(); ++v) {
        assert(v == 0 || visited[v]);
        assert(sam.nodes[v].link == before.nodes[v].link);
        assert(sam.nodes[v].len == before.nodes[v].len);
        assert(sam.nodes[v].original() == before.nodes[v].original());
        for (int k = 0; k < 2; ++k) assert(sam.next(v, k) == before.next(v, k));
    }
}

template<int W, char base>
inline void transitions(const string &s, const SuffixAutomaton<W, base> &sam) {
    auto counts = sam.substring_occurrences();
    for (int v = 0; v < int(sam.nodes.size()); ++v) {
        auto &node = sam.nodes[v];
        string w = s.substr(node.first_pos + 1 - node.len, node.len);
        vector<int> expected(W);
        for (int i = 0; i + node.len < int(s.size()); ++i)
            if (s.compare(i, node.len, w) == 0) ++expected[sam.ord(s[i + node.len])];
        for (int k = 0; k < W; ++k) {
            int to = sam.next(v, k);
            if (!expected[k]) assert(to == -1);
            else {
                assert(0 < to && to < int(counts.size()));
                assert(counts[to] == expected[k]);
                int r = sam.nodes[to].first_pos;
                assert(s[r] == char(k + base) && s.compare(r - node.len, node.len, w) == 0);
            }
        }
    }
}

template<int W>
inline void boundary(mt19937 &rng) {
    SuffixAutomaton<W, CHAR_MIN> sam;
    string s;
    for (int k : {W - 1, 0, W / 2, 1, W - 2, W / 2 - 1}) {
        s += char(CHAR_MIN + k);
        sam.add(s.back());
        transitions(s, sam);
    }
    for (int i = 0; i < 320; ++i) {
        int k = i % 4 == 0 ? 1 : int(rng() % W);
        s += char(CHAR_MIN + k);
        sam.add(s.back());
    }
    transitions(s, sam);
    auto match = sam.longest_common_substring(s);
    assert(match.s_l == 0 && match.t_l == 0 && match.s_r == int(s.size()) && match.t_r == match.s_r);
}

template<int W, char base>
inline void scan_check(mt19937 &rng) {
    for (int n : {0, 1, 23, 55, W}) {
        string s;
        for (int i = 0; i < n; ++i) s += char(base + (n == W ? i : int(rng() % (i % 7 ? 4 : W))));
        SuffixAutomaton<W, base> sam(s);
        string t;
        while (t.size() < 128000) {
            if (!s.empty() && rng() % 17 == 0) t += s;
            t += char(base + int(rng() % 6));
            if (rng() % 19 == 0) t += char(CHAR_MIN + int(rng() % 256));
        }
        t += s;
        vector<int> dp(n + 1), expected(t.size() + 1);
        for (int i = 1; i <= int(t.size()); ++i) {
            for (int j = n; j; --j) {
                dp[j] = t[i - 1] == s[j - 1] ? dp[j - 1] + 1 : 0;
                expected[i] = max(expected[i], dp[j]);
            }
        }
        auto check_scan = [&](const auto &text) {
            vector<int> seen(expected.size());
            int last = 0;
            sam.scan(text, [&](int v, int len, int end) {
                assert(last < end && end <= int(t.size()));
                assert(v > 0 && v < int(sam.nodes.size()) && 0 < len && len <= end);
                const auto &u = sam.nodes[v];
                assert(sam.nodes[u.link].len < len && len <= u.len);
                assert(s.compare(u.first_pos + 1 - len, len, t, end - len, len) == 0);
                seen[end] = len;
                last = end;
            });
            assert(seen == expected);
            auto best = sam.longest_common_substring(text);
            assert(best.t_r == max_element(expected.begin(), expected.end()) - expected.begin());
            assert(best.t_r - best.t_l == n && best.s_l == 0 && best.s_r == n);
        };
        struct Range {
            const string &text;
            auto begin() const { return text.begin(); }
            auto end() const { return text.end(); }
        };
        check_scan(Range{t});
        for (int i = 0; i < 1024; ++i) {
            auto part = string_view(t).substr(17 * i, 17);
            auto best = sam.longest_common_substring(part);
            int answer = 0;
            for (int l = 0; l < 17; ++l) {
                int len = 0;
                while (len < 17 - l && s.find(part.substr(l, len + 1)) != string::npos) ++len;
                answer = max(answer, len);
            }
            assert(best.s_r - best.s_l == answer && best.t_r - best.t_l == answer);
            assert(part.substr(best.t_l, answer) == s.substr(best.s_l, answer));
        }
        check_scan(t);
        auto copy = sam;
        char c = char(base + W - 1);
        sam.add(c);
        auto longer = sam.longest_common_substring(s + c);
        auto original = copy.longest_common_substring(s + c);
        assert(longer.s_r == n + 1 && longer.t_r == n + 1 && longer.s_l == 0 && longer.t_l == 0);
        assert(original.s_r == n && original.t_r == n && original.s_l == 0 && original.t_l == 0);
    }
}

inline void self_check() {
    for (int n = 0; n <= 10; ++n) for (int mask = 0; mask < (1 << n); ++mask) {
        string s(n, 'a');
        for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1;
        SuffixAutomaton<2> sam(s);
        check(s, sam);
        SuffixAutomaton<2> online;
        check_distinct("", online);
        for (int i = 0; i < n; ++i) {
            online.add(s[i]);
            check_distinct(s.substr(0, i + 1), online);
        }
        SuffixAutomaton<2> chunks(s.substr(0, n / 2));
        check(s.substr(0, n / 2), chunks);
        chunks.build(s.substr(n / 2));
        chunks.build(string());
        check(s, chunks);
        for (char c : {'b', 'a', 'b'}) {
            s += c;
            sam.add(c);
            check(s, sam);
        }
    }
    mt19937 rng(311);
    boundary<12>(rng);
    boundary<13>(rng);
    boundary<32>(rng);
    boundary<33>(rng);
    boundary<65>(rng);
    boundary<256>(rng);
    scan_check<13, 'a'>(rng);
    scan_check<26, 'a'>(rng);
    scan_check<256, CHAR_MIN>(rng);
    string bytes;
    for (int i = 0; i < 256; ++i) bytes += char(CHAR_MIN + i);
    SuffixAutomaton<256, CHAR_MIN> full(bytes);
    transitions(bytes, full);
    for (int n : {65533, 65534, 65535, 65536}) {
        SuffixAutomaton<26> chain(string(n, 'a'));
        string text(n * 8, 'a');
        text[2 * n] = 'b';
        text[4 * n] = '#';
        int seen = 0;
        chain.scan(text, [&](int v, int len, int r) {
            int start = r <= 2 * n ? 0 : r <= 4 * n ? 2 * n + 1 : 4 * n + 1;
            assert(len == min(n, r - start) && v == len);
            ++seen;
        });
        assert(seen == int(text.size()) - 2);
    }
    for (int tc = 0; tc < 100; ++tc) {
        string text;
        SuffixAutomaton<26> sam;
        for (int i = 0; i < 80; ++i) {
            text += char('a' + rng() % (tc % 2 ? 5 : 26));
            sam.add(text.back());
            if (i % 10 == 0) transitions(text, sam);
        }
        auto copy = sam;
        sam.build(string("xyzzzy"));
        transitions(text, copy);
        transitions(text + "xyzzzy", sam);
    }
    string s(100000, 'a');
    for (char &c : s) c += rng() % 26;
    SuffixAutomaton<26> large(s);
    long long total = 0;
    for (int v = 1; v < (int)large.nodes.size(); ++v)
        total += large.nodes[v].len - large.nodes[large.nodes[v].link].len;
    assert(total > INT_MAX);
    assert(large.count_distinct_substrings() == total);
    const int n = 300000;
    string repeated(n, 'a');
    SuffixAutomaton<2> chain(repeated);
    vector<int> positions;
    chain.for_each_occurrence("a", [&](int p) { positions.push_back(p); });
    sort(positions.begin(), positions.end());
    assert(positions.size() == n);
    for (int i = 0; i < n; ++i) assert(positions[i] == i);
    chain.add('b');
    for (int i = 0; i < 10000; ++i) {
        int count = 0;
        chain.for_each_occurrence("b", [&](int p) { assert(p == n); ++count; });
        assert(count == 1);
    }
    int expected_boundary = 0;
    chain.for_each_occurrence("", [&](int p) { assert(p == expected_boundary); ++expected_boundary; });
    assert(expected_boundary == n + 2);
    auto copied = chain;
    chain.build(string("ab"));
    vector<int> old_positions, new_positions;
    copied.for_each_occurrence("b", [&](int p) { old_positions.push_back(p); });
    chain.for_each_occurrence("b", [&](int p) { new_positions.push_back(p); });
    sort(new_positions.begin(), new_positions.end());
    assert(old_positions == vector<int>({n}));
    assert(new_positions == vector<int>({n, n + 2}));
    for (int tc = 0; tc < 300; ++tc) {
        string text(rng() % 35, 'a');
        for (char &c : text) c += rng() % 2;
        SuffixAutomaton<2> sam(text);
        check(text, sam);
    }
}

int main() {
    self_check();
}
