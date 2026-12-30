#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../string/trie/trie.cpp"
#include "../string/trie/trie.cpp"

template<int W, class F>
inline void check(const MappedTrie<W, F>& trie, const vector<pair<string, int>>& entries) {
    const auto& const_trie = trie;
    static_assert(is_same_v<decltype(const_trie.idxs(0)), vector<int>>);
    assert(const_trie.idxs(-1).empty());
    auto index = const_trie.prefix_intervals();
    auto sorted = entries;
    stable_sort(sorted.begin(), sorted.end(), [&](const auto& a, const auto& b) {
        return lexicographical_compare(a.first.begin(), a.first.end(), b.first.begin(), b.first.end(),
            [&](char x, char y) { return trie.f(x) < trie.f(y); });
    });
    vector<int> order;
    set<string> prefixes{""};
    for (const auto& [word, id] : sorted) {
        order.push_back(id);
        for (int i = 1; i <= (int)word.size(); ++i) prefixes.insert(word.substr(0, i));
    }
    assert(index.order == order && index.range.size() == trie.v.size());
    for (const auto& prefix : prefixes) {
        int node = trie.find(prefix);
        assert(node >= 0);
        auto [l, r] = index.range[node];
        assert(0 <= l && l <= r && r <= (int)order.size());
        vector<int> expected;
        vector<int> terminal_ids;
        for (const auto& [word, id] : sorted) {
            if (word.compare(0, prefix.size(), prefix) == 0) expected.push_back(id);
            if (word == prefix) terminal_ids.push_back(id);
        }
        assert(vector<int>(order.begin() + l, order.begin() + r) == expected);
        assert(const_trie.idxs(node) == terminal_ids);
        vector<int> iterated;
        for (int id : const_trie.idxs(node)) iterated.push_back(id);
        assert(iterated == terminal_ids);
        auto copied = const_trie.idxs(node);
        copied.push_back(123);
        assert(const_trie.idxs(node) == terminal_ids);
        assert(trie.id(node) == (terminal_ids.empty() ? -1 : terminal_ids.back()));
    }
}

template<int W>
inline void check_alphabet_boundary() {
    Trie<W, '\0'> trie;
    check(trie, {});
    string high(1, char(min(W, 256) - 1));
    vector<pair<string, int>> entries{{high, 9}, {"", 6}, {string(1, '\0'), 3},
        {high + high, 4}, {high, 2}, {high, 9}};
    for (const auto& [word, id] : entries) trie.add(word, id);
    check(trie, entries);
    auto old = trie;
    for (int i = 0; i < min(W, 256); ++i) {
        string word = high + string(1, char((min(W, 256) - 1) - i));
        int child = trie.add(word, -i);
        assert(child == trie.find(trie.find(high), word.back()));
        entries.emplace_back(word, -i);
    }
    check(trie, entries);
    assert(old.v.size() == size_t(W == 1 ? 3 : 4));
    assert(old.id(old.find(high)) == 9);
}

inline void check_mapping() {
    auto f = [](char c) { return (c & 31) * 10000000; };
    MappedTrie<1000000000, decltype(f)> trie(f);
    int a = trie.add("a", -1);
    int z = trie.add("Z", INT_MIN);
    int b = trie.add("Ab", 8);
    int c = trie.add("aC", 9);
    int root = trie.add("", 21);
    int ab = trie.add("AB", INT_MAX);
    assert(a == 1 && z == 2 && b == 3 && c == 4 && root == 0 && ab == b);
    assert(trie.find("A") == a && trie.find(a, 'Z') == -1 && trie.find("z") == z);
    assert(trie.idxs(a) == vector<int>{-1} && trie.id(z) == INT_MIN);
    assert((trie.idxs(trie.find("ab")) == vector<int>{8, INT_MAX}));
    assert(trie.idxs(INT_MIN).empty() && trie.id(INT_MIN) == -1);
    auto info = trie.prefix_intervals();
    assert((info.order == vector<int>{21, -1, 8, INT_MAX, 9, INT_MIN}));
    assert((info.range == vector<pair<int, int>>{{0, 6}, {1, 5}, {5, 6}, {2, 4}, {4, 5}}));
}

inline void check_binary() {
    Trie<2, '0'> trie;
    vector<pair<string, int>> entries;
    for (string word : {"0", "1", "01", "010", "00", "11", "001", "10", "011", "101", "100", "", "11"}) {
        int id = -int(word.size());
        int node = trie.add(word, id);
        entries.emplace_back(word, id);
        assert(node == trie.find(word));
        check(trie, entries);
    }
}

inline void self_check() {
    Trie<3, 'a'> fixed;
    vector<pair<string, int>> fixed_entries{{"", 5}, {"", 5}, {"ab", 7}, {"ab", 2}, {"ab", 7}};
    for (const auto& [word, id] : fixed_entries) fixed.add(word, id);
    check(fixed, fixed_entries);
    auto saved = fixed.idxs(fixed.find("ab"));
    fixed.add("ab", 9);
    fixed.add(string(1000, 'c'), 10);
    assert((saved == vector<int>{7, 2, 7}));
    mt19937 rng(147);
    for (int tc = 0; tc < 800; ++tc) {
        auto f = [tc](char c) { return tc % 2 ? 'c' - c : c - 'a'; };
        MappedTrie<3, decltype(f)> trie(f);
        vector<pair<string, int>> entries;
        check(trie, entries);
        int n = rng() % 35;
        for (int i = 0; i < n; ++i) {
            string word(rng() % 10, 'a');
            for (auto& c : word) c += rng() % 3;
            if (i % 4 == 0 && !entries.empty()) word = entries.back().first;
            int id = int(rng() % 9) - 4;
            entries.emplace_back(word, id);
            trie.add(word, id);
        }
        check(trie, entries);
        auto snapshot = trie.prefix_intervals();
        auto old_order = snapshot.order;
        auto old_range = snapshot.range;
        trie.add("ccba", 99);
        entries.emplace_back("ccba", 99);
        check(trie, entries);
        assert(snapshot.order == old_order && snapshot.range == old_range);
    }
    check_binary();
    check_mapping();
    check_alphabet_boundary<1>();
    check_alphabet_boundary<2>();
    check_alphabet_boundary<4>();
    check_alphabet_boundary<31>();
    check_alphabet_boundary<32>();
    check_alphabet_boundary<33>();
    check_alphabet_boundary<63>();
    check_alphabet_boundary<64>();
    check_alphabet_boundary<65>();
    check_alphabet_boundary<255>();
    check_alphabet_boundary<256>();
    check_alphabet_boundary<257>();
    Trie<256, '\0'> bytes;
    vector<pair<string, int>> entries = {{"", 4}, {string(1, '\0'), 3}, {string(1, char(255)), 3}};
    for (const auto& [word, id] : entries) bytes.add(word, id);
    check(bytes, entries);
    auto single = [](char) { return 0; };
    MappedTrie<1, decltype(single)> deep(single);
    deep.add(string(200000, 'a'), 7);
    auto index = deep.prefix_intervals();
    assert(index.order == vector<int>{7});
    for (auto range : index.range) assert(range == make_pair(0, 1));
}

int main() {
    Trie<> trie;
    string storage = "zabz";
    auto slice = string_view(storage).substr(1, 2);
    int ab = trie.add(slice, 3);
    int empty = trie.add("", 7);
    int duplicate = trie.add("ab", 5);
    int ac = trie.add("ac", 8);
    const auto& view = trie;
    assert(empty == 0 && ab == 2 && duplicate == ab && ac == 3);
    assert(view.find(slice) == ab && view.find(1, 'b') == ab);
    assert(view.find("a") == 1 && view.id(1) == -1);
    assert(view.find("ba") == -1 && view.find(ab, 'a') == -1 && view.id(-1) == -1);
    assert(view.id(0) == 7 && view.id(ab) == 5 && view.idxs(ab) == vector<int>({3, 5}));
    auto index = view.prefix_intervals();
    assert(index.order == vector<int>({7, 3, 5, 8}) && index.range[1] == make_pair(1, 4));
    self_check();
}
