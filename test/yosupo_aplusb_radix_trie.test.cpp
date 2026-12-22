#define STANDALONE

#include <algorithm>
#include <array>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using namespace std;
#include "../string/trie/radix_trie.cpp"
#include "../string/trie/radix_trie.cpp"

template<int W, char start = 0>
void check(vector<string> words) {
    const RadixTrie<W, start> trie(words);
    vector<int> order(words.size());
    iota(order.begin(), order.end(), 0);
    stable_sort(order.begin(), order.end(), [&](int i, int j) { return words[i] < words[j]; });
    assert(trie.order == order);
    auto query = [&](string_view prefix) {
        auto [l, r] = trie.range(prefix);
        assert(0 <= l && l <= r && r <= int(words.size()));
        int p = l;
        for (int id : order) {
            if (string_view(words[id]).substr(0, prefix.size()) == prefix) {
                assert(p < r && trie.order[p] == id);
                ++p;
            }
        }
        assert(p == r);
        if (l == r) assert(l == 0);
    };
    query("");
    for (auto word : words) {
        for (size_t i = 0; i <= word.size(); ++i) query(string_view(word).substr(0, i));
        word.push_back(start);
        query(word);
        word.front() = char(static_cast<unsigned char>(start) + W - 1);
        query(word);
    }
}

template<int W>
void random_check(mt19937& rng) {
    for (int t = 0; t < 80; ++t) {
        vector<string> words(rng() % 25);
        for (int i = 0; i < int(words.size()); ++i) {
            if (i && rng() % 3 == 0) words[i] = words[rng() % i];
            int n = rng() % 14;
            for (int j = 0; j < n; ++j) words[i].push_back(char(rng() % W));
        }
        check<W>(words);
    }
}

int main() {
    check<26, 'a'>({});
    check<26, 'a'>({"a"});
    check<26, 'a'>(vector<string>(40, ""));
    check<26, 'a'>(vector<string>(40, string(30, 'a')));
    check<1, char(255)>({"", string(20, char(255))});
    const string base = "abcdefghijklmnopqrstuvwxyz";
    for (int i = 0; i <= int(base.size()); ++i) {
        auto s = base.substr(0, i);
        check<26, 'a'>({base, s + "zzz", s, s, "", base, s + "aaa"});
        check<26, 'a'>({s, base, s, base, s});
    }
    vector<string> bytes;
    for (int i = 255; i >= 0; --i) bytes.push_back(string(1, char(i)));
    check<256>(bytes);
    mt19937 rng(8123);
    random_check<1>(rng);
    random_check<2>(rng);
    random_check<4>(rng);
    random_check<5>(rng);
    random_check<256>(rng);

    struct Word {
        string s;
        operator string_view() const { return s; }
    };
    auto trie = RadixTrie<>(vector<Word>{{"abcde"}, {"abcd"}, {"abcde"}, {"ab"}, {""}});
    assert(trie.order == vector<int>({4, 3, 1, 0, 2}));
    assert(trie.range("abc") == make_pair(2, 5));
    const string path(200000, 'a');
    const RadixTrie<> deep(vector<string_view>{path, path});
    assert(deep.range(path) == make_pair(0, 2));
    assert(deep.range(string_view(path).substr(0, path.size() - 1)) == make_pair(0, 2));
    assert(deep.range(string(100000, 'a') + "b") == make_pair(0, 0));
    vector<string_view> nested;
    for (int i = 4000; i >= 0; --i) nested.push_back(string_view(path).substr(0, i));
    const RadixTrie<1> chain(nested);
    for (int i = 0; i <= 4000; ++i) assert(chain.range(nested[i]) == make_pair(4000 - i, 4001));

    vector<string> many_empty(100000);
    const RadixTrie<256, 0> empty_trie(many_empty);
    assert(empty_trie.range("") == make_pair(0, 100000));
    assert(empty_trie.range(string(1, char(0))) == make_pair(0, 0));

    vector<string> many_bytes(100000);
    for (int i = 0; i < 100000; ++i) many_bytes[i] = string(1, char(i % 256));
    const RadixTrie<256, 0> byte_trie(many_bytes);
    assert(byte_trie.range("") == make_pair(0, 100000));
    int byte_total = 0;
    for (int c = 0; c < 256; ++c) {
        auto [l, r] = byte_trie.range(string(1, char(c)));
        int expected = 100000 / 256 + (c < 100000 % 256);
        assert(l == byte_total && r - l == expected);
        byte_total = r;
    }
    assert(byte_total == 100000);
}
