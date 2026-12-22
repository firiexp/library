#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../string/palindrome/palindromic_tree.cpp"

template<int W, int start = 'a'>
void check_parents(const string &s) {
    PalindromicTree<W, start> full(s);
    PalindromicTree<W, start, true> prefix(s.substr(0, s.size() / 2));
    auto pt = prefix;
    pt.reserve(s.size());
    pt.build(s.substr(s.size() / 2));
    assert(prefix.s == s.substr(0, s.size() / 2));
    assert(pt.s == s && pt.path == full.path && pt.last == full.last);
    assert(pt.nodes.size() == full.nodes.size() && pt.count() == full.count());
    auto dp = pt.min_partitions();
    auto expected = full.min_partitions();
    assert(dp.count == expected.count && dp.prev == expected.prev);
    PalindromicPartition<W, start> online(s);
    assert(online.partitions().count == expected.count);
    assert(online.partitions().prev == expected.prev);
    for (int v = 0; v < (int)pt.nodes.size(); ++v) {
        const auto &a = pt.nodes[v];
        const auto &b = full.nodes[v];
        assert(a.link == b.link && a.len == b.len && a.first_pos == b.first_pos && a.occ == b.occ);
        if (v < 2) {
            assert(a.parent == -1);
            continue;
        }
        int p = a.parent;
        assert(0 <= p && p < v && pt.nodes[p].len == a.len - 2);
        int c = static_cast<unsigned char>(s[a.first_pos]) - start;
        assert(full.nodes[p].next[c] == v);
    }
}

void parent_check() {
    check_parents<1, 255>(string(1, char(255)));
    check_parents<2, 254>(string{char(255), char(254), char(255)});
    check_parents<4, '0'>("011003322330");
    check_parents<5>("abcdeedcba");
    check_parents<26>(string(30000, 'a') + "baaa");
    for (int n = 0; n <= 10; ++n) {
        for (unsigned mask = 0; mask < (1u << n); ++mask) {
            string s(n, 'a');
            for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1u;
            check_parents<2>(s);
            check_parents<26>(s);
        }
    }
    string bytes(1100, char(255));
    for (int i = 0; i < 256; ++i) bytes += char(i);
    for (int i = 0; i < 1600; ++i) {
        char a = 1 + i % 64, b = 70 + i / 64;
        for (int c : {200, 201, 202, 203, 200, 201}) {
            bytes += string{char(c), a, b, a, char(c), char(0)};
        }
    }
    check_parents<256, 0>(bytes);
    PalindromicTree<256, 0, true> pt(bytes);
    pt.build(pt.s);
    assert(pt.s == bytes + bytes);
    assert((pt.path == PalindromicTree<256, 0>(bytes + bytes).path));
}

void verify_count(const PalindromicTree<2>& pt) {
    vector<int> expected(pt.nodes.size());
    vector<int> occ;
    for (const auto& node : pt.nodes) occ.push_back(node.occ);
    expected[1] = pt.s.size();
    for (int v = 2; v < (int)pt.nodes.size(); ++v) {
        const auto& node = pt.nodes[v];
        assert(0 <= node.link && node.link < v);
        string palindrome = pt.s.substr(node.first_pos - node.len + 1, node.len);
        for (int i = 0; i + node.len <= (int)pt.s.size(); ++i) {
            expected[v] += pt.s.compare(i, node.len, palindrome) == 0;
        }
    }
    assert(pt.count() == expected);
    assert(pt.count() == expected);
    for (int v = 0; v < (int)pt.nodes.size(); ++v) {
        assert(pt.nodes[v].occ == occ[v]);
    }
}

void self_check() {
    for (int n = 0; n <= 16; ++n) {
        for (unsigned mask = 0; mask < (1u << n); ++mask) {
            string s(n, 'a');
            for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1;
            verify_count(PalindromicTree<2>(s));
        }
    }

    for (const string& s : {string(32, 'a'), string(32, 'b'),
                            string("abababababababab"), string("aababbabaaabbabba")}) {
        PalindromicTree<2> pt;
        verify_count(pt);
        for (char c : s) {
            pt.add(c);
            verify_count(pt);
        }
    }

    const int n = 10000;
    PalindromicTree<2> pt(string(n, 'a'));
    for (int step = 0; step < 2; ++step) {
        vector<int> counts = pt.count();
        assert(counts.size() == (size_t)(n + step + 2));
        assert(counts[0] == 0 && counts[1] == n + step);
        for (int v = 2; v < (int)pt.nodes.size(); ++v) {
            assert(pt.nodes[v].link < v);
            assert(counts[v] == n + step - pt.nodes[v].len + 1);
        }
        assert(pt.count() == counts);
        if (step == 0) pt.add('a');
    }
}

template<int W, int start>
void verify_partitions(const PalindromicTree<W, start> &pt) {
    const string &s = pt.s;
    int n = s.size();
    vector<vector<bool>> palindrome(n, vector<bool>(n));
    for (int l = n - 1; l >= 0; --l) for (int r = l; r < n; ++r) {
        palindrome[l][r] = s[l] == s[r] && (r - l < 2 || palindrome[l + 1][r - 1]);
    }
    vector<int> expected(n + 1, n + 1);
    expected[0] = 0;
    for (int r = 1; r <= n; ++r) for (int l = 0; l < r; ++l) {
        if (palindrome[l][r - 1]) expected[r] = min(expected[r], expected[l] + 1);
    }
    auto counts = pt.count();
    auto dp = pt.min_partitions();
    assert(dp.count == expected);
    PalindromicPartition<W, start> online;
    PalindromicTree<W, start> prefixes;
    assert(online.count() == 0);
    assert(online.partitions().count == vector<int>{0});
    assert(online.partitions().prev == vector<int>{-1});
    for (int i = 0; i < n; ++i) {
        int count = online.add(s[i]);
        prefixes.add(s[i]);
        assert(count == expected[i + 1]);
        auto prefix = prefixes.min_partitions();
        assert(online.partitions().count == prefix.count);
        assert(online.partitions().prev == prefix.prev);
    }
    assert(online.partitions().count == dp.count);
    assert(online.partitions().prev == dp.prev);
    PalindromicPartition<W, start> chunks(s.substr(0, n / 2));
    auto copy = chunks;
    copy.reserve(n);
    copy.build(s.substr(n / 2));
    copy.build("");
    assert(chunks.count() == expected[n / 2]);
    assert(copy.partitions().count == dp.count);
    assert(copy.partitions().prev == dp.prev);
    assert(dp.prev.size() == (size_t)n + 1 && dp.prev[0] == -1);
    for (int prefix = 1; prefix <= n; ++prefix) {
        int parts = 0;
        for (int r = prefix; r > 0; r = dp.prev[r]) {
            int l = dp.prev[r];
            assert(0 <= l && l < r);
            assert(palindrome[l][r - 1]);
            assert(dp.count[r] == dp.count[l] + 1);
            ++parts;
        }
        assert(parts == expected[prefix]);
    }
    auto again = pt.min_partitions();
    assert(again.count == dp.count && again.prev == dp.prev);
    assert(pt.count() == counts);
}

void partition_check() {
    verify_partitions(PalindromicTree<1, 255>(string(49, char(255))));
    verify_partitions(PalindromicTree<2, 254>(string{char(255), char(254), char(255)}));
    string bytes;
    for (int i = 0; i < 256; ++i) bytes += char(i);
    verify_partitions(PalindromicTree<256, 0>(bytes));
    for (int n = 0; n <= 13; ++n) for (unsigned mask = 0; mask < (1u << n); ++mask) {
        string s(n, 'a');
        for (int i = 0; i < n; ++i) s[i] += (mask >> i) & 1;
        verify_partitions(PalindromicTree<2>(s));
    }
    mt19937 rng(234);
    for (int tc = 0; tc < 1000; ++tc) {
        string s(1 + rng() % 100, 'a');
        for (char &c : s) c += rng() % 3;
        PalindromicTree<3> pt(s.substr(0, s.size() / 2));
        verify_partitions(pt);
        pt.build(s.substr(s.size() / 2));
        verify_partitions(pt);
    }
    for (const string &s : {string(100, 'a'), string("abababababababab"), string("abacdcababcbab")}) {
        PalindromicTree<4> pt;
        verify_partitions(pt);
        for (char c : s) {
            pt.add(c);
            verify_partitions(pt);
        }
    }
    string zimin;
    for (char c = 'a'; c <= 'h'; ++c) zimin = zimin + c + zimin;
    verify_partitions(PalindromicTree<8>(zimin));
    PalindromicTree<2> uniform(string(300000, 'a'));
    auto dp = uniform.min_partitions();
    for (int i = 1; i <= 300000; ++i) assert(dp.count[i] == 1 && dp.prev[i] == 0);
    PalindromicPartition<2> online;
    online.reserve(300000);
    for (int i = 0; i < 300000; ++i) {
        int count = online.add('a');
        assert(count == 1);
        assert(online.partitions().prev.back() == 0);
    }
    online.reserve(300001);
    int parts = online.add('b');
    assert(parts == 2 && online.partitions().prev.back() == 300000);
    string middle(200000, 'a');
    PalindromicPartition<26> ends;
    ends.reserve(middle.size() + 2);
    ends.add('b');
    ends.build(middle);
    parts = ends.add('b');
    assert(parts == 1 && ends.partitions().prev.back() == 0);
    string periodic;
    periodic.reserve(200001);
    for (int i = 0; i < 100000; ++i) periodic += "ab";
    PalindromicPartition<3> alternating(periodic);
    alternating.reserve(200001);
    parts = alternating.add('c');
    assert(parts == 3 && alternating.partitions().prev.back() == 200000);
    auto reference = PalindromicTree<3>(periodic + 'c').min_partitions();
    assert(alternating.partitions().count == reference.count);
    assert(alternating.partitions().prev == reference.prev);
    PalindromicPartition<2, '0'> digits("01010");
    assert(digits.count() == 1);
    int count = digits.add('1');
    assert(count == 2);
}

int main() {
    parent_check();
    self_check();
    partition_check();
}
