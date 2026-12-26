#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/automaton/dfa.cpp"
#include "../string/automaton/kth_word.cpp"
#include "../string/automaton/kth_word.cpp"
#include "../string/automaton/avoid_patterns.cpp"

template<int W>
bool accepts(const DFA<W>& a, const vector<int>& word) {
    int v = a.initial;
    for (int c : word) {
        if (v == -1) return false;
        assert(0 <= c && c < W);
        v = a.next[v][c];
    }
    return v != -1 && a.accept[v];
}

template<int W>
void check(const DFA<W>& a, int max_length = 8) {
    auto original = a;
    string alphabet(W, '\0');
    for (int c = 0; c < W; ++c) alphabet[c] = char(W - 1 - c);
    DFAKthWord index(a, max_length);
    DFAKthWord bounded(a, max_length, 3);
    for (int n = 0; n <= max_length; ++n) {
        vector<vector<int>> words;
        vector<int> word(n);
        auto enumerate = [&](auto&& self, int pos) -> void {
            if (pos == n) {
                if (accepts(a, word)) words.push_back(word);
                return;
            }
            for (int c = 0; c < W; ++c) {
                word[pos] = c;
                self(self, pos + 1);
            }
        };
        enumerate(enumerate, 0);
        for (size_t k = 0; k < words.size(); ++k) {
            auto result = kth_word(a, n, k);
            assert(result && *result == words[k]);
            assert(index.kth(n, k) == result);
            if (k <= 3) assert(bounded.kth(n, k) == result);
            string expected;
            for (int c : words[k]) expected.push_back(alphabet[c]);
            assert(kth_word(a, n, k, alphabet) == expected);
            assert(index.kth(n, k, alphabet) == expected);
            assert(accepts(a, *result));
            if (k) assert(words[k - 1] < *result);
        }
        assert(!kth_word(a, n, words.size()));
        assert(!kth_word(a, n, ULLONG_MAX));
        assert(!kth_word(a, n, words.size(), alphabet));
        assert(!index.kth(n, words.size(), alphabet));
        assert(!index.kth(n, words.size()));
        assert(!index.kth(n, ULLONG_MAX));
        if (words.size() <= 3) assert(!bounded.kth(n, words.size()));
    }
    assert(a.next == original.next && a.accept == original.accept && a.initial == original.initial);
}

template<int W>
void compare_layers(const DFA<W>& a, int n) {
    using Wide = __uint128_t;
    const Wide limit = Wide(ULLONG_MAX) + 1;
    int s = a.next.size();
    vector<vector<Wide>> dp(n + 1, vector<Wide>(s));
    for (int v = 0; v < s; ++v) dp[0][v] = a.accept[v];
    for (int i = 1; i <= n; ++i) {
        for (int v = 0; v < s; ++v) {
            for (int to : a.next[v]) if (to >= 0) dp[i][v] += dp[i - 1][to];
            dp[i][v] = min(limit, dp[i][v]);
        }
    }
    DFAKthWord index(a, n), capped(a, n, ULLONG_MAX - 1);
    for (int i : {0, 1, 2, 62, 63, 64, 65, 127, 128, 129, n / 2, n - 1, n}) {
        for (auto k : {0ULL, 1ULL, 123456789ULL, ULLONG_MAX - 1, ULLONG_MAX}) {
            auto result = index.kth(i, k);
            assert(result == kth_word(a, i, k));
            if (k < ULLONG_MAX) assert(result == capped.kth(i, k));
            assert(bool(result) == (Wide(k) < dp[i][a.initial]));
            if (!result) continue;
            assert(int(result->size()) == i && accepts(a, *result));
            int v = a.initial;
            Wide rank = 0;
            for (int j = 0; j < i; ++j) {
                int c = (*result)[j];
                for (int d = 0; d < c; ++d) {
                    int to = a.next[v][d];
                    if (to >= 0) rank += dp[i - 1 - j][to];
                }
                v = a.next[v][c];
            }
            assert(rank == k);
        }
    }
}

void check_table() {
    DFA<2> except_zero{{{0, 1}, {1, 1}}, {false, true}, 0};
    compare_layers(except_zero, 257);
    assert(!kth_word(except_zero, 64, ULLONG_MAX));
    assert(kth_word(except_zero, 64, ULLONG_MAX - 1) == optional<vector<int>>(vector<int>(64, 1)));
    assert(kth_word(except_zero, 65, ULLONG_MAX));
    compare_layers(DFA<2>{{{0, 1}, {1, -1}}, {true, true}, 0}, 2500);
    compare_layers(DFA<4>{{{0, -1, 0, 0}}, {true}, 0}, 177);
    compare_layers(DFA<1>{{{1}, {2}, {3}, {4}, {5}, {2}}, {true, false, false, true, true, false}, 0}, 2777);
    DFA<2> periodic{{{1, 1}, {0, 0}}, {true, false}, 0};
    DFAKthWord index(periodic, INT_MAX);
    assert(!index.kth(INT_MAX, 0));
    assert(!index.kth(INT_MAX - 2, ULLONG_MAX));
    assert(!kth_word(periodic, INT_MAX, 0));
    for (int s : {63, 64, 65, 131, 251}) {
        DFA<2> a{vector<array<int, 2>>(s), vector<char>(s), s - 1};
        for (int i = 0; i < s; ++i) a.next[i].fill((i + 1) % s);
        a.accept[0] = a.accept[s - 1] = a.accept[63 % s] = true;
        compare_layers(a, 601);
    }
}

int main() {
    check_table();
    DFA<300> wide{vector<array<int, 300>>(2), {false, true}, 0};
    for (auto& row : wide.next) row.fill(-1);
    wide.next[0][256] = wide.next[0][299] = 1;
    DFAKthWord wide_index(wide, 1, 2);
    assert(wide_index.kth(1, 1) == optional<vector<int>>(vector<int>{299}));
    assert(kth_word(wide, 1, 0) == optional<vector<int>>(vector<int>{256}));
    assert(!wide_index.kth(1, 2));
    check(DFA<2>{});
    check(DFA<2>{{{-1, -1}}, {true}, 0});
    check(DFA<2>{{{0, 0}}, {false}, 0});
    check(DFA<2>{{{0, -1}}, {true}, 0});
    check(DFA<2>{{{0, 0}}, {true}, -1});
    DFA<2> all{{{0, 0}}, {true}, 0};
    check(all);
    DFAKthWord all_index(all, 200);
    DFAKthWord first_index(all, 200, 0);
    for (int n = 0; n <= 200; ++n) {
        for (auto k : {0ULL, 1ULL, 1ULL << 63, ULLONG_MAX}) {
            assert(all_index.kth(n, k) == kth_word(all, n, k));
        }
        assert(first_index.kth(n, 0) == optional<vector<int>>(vector<int>(n)));
    }
    auto changed = all;
    DFAKthWord snapshot(changed, 2);
    changed.next.clear();
    changed.accept.clear();
    changed.initial = -1;
    assert(snapshot.kth(2, 3) == optional<vector<int>>({1, 1}));
    auto copy = snapshot;
    assert(copy.kth(2, 1) == optional<vector<int>>({0, 1}));
    for (int n : {0, 1, 63, 64, 65, 200}) {
        assert(kth_word(all, n, 0) == optional<vector<int>>(vector<int>(n, 0)));
    }
    assert(!kth_word(all, 63, ULLONG_MAX));
    assert(!kth_word(all, 63, 1ULL << 63));
    assert(kth_word(all, 63, (1ULL << 63) - 1) == optional<vector<int>>(vector<int>(63, 1)));
    assert(kth_word(all, 64, ULLONG_MAX) == optional<vector<int>>(vector<int>(64, 1)));
    vector<int> large(200);
    fill(large.end() - 64, large.end(), 1);
    assert(kth_word(all, 200, ULLONG_MAX) == optional<vector<int>>(large));
    DFA<2> only_b{{{-1, 0}}, {true}, 0};
    assert(kth_word(only_b, 1024, 0) == optional<vector<int>>(vector<int>(1024, 1)));
    assert(!kth_word(only_b, 1024, 1));
    DFA<256> bytes{vector<array<int, 256>>(1), {true}, 0};
    for (int n : {0, 1, 7, 8, 9, 128}) {
        assert(kth_word(bytes, n, 0) == optional<vector<int>>(vector<int>(n, 0)));
        if (n < 8) assert(!kth_word(bytes, n, ULLONG_MAX));
        else {
            vector<int> expected(n);
            fill(expected.end() - 8, expected.end(), 255);
            assert(kth_word(bytes, n, ULLONG_MAX) == optional<vector<int>>(expected));
        }
    }
    bytes.next[0].fill(-1);
    bytes.next[0][255] = 0;
    check(bytes, 1);
    assert(kth_word(bytes, 128, 0) == optional<vector<int>>(vector<int>(128, 255)));
    assert(!kth_word(bytes, 128, 1));
    auto avoid = avoid_patterns<2, 'a'>({"aa", "aa", "bab"});
    check(avoid);
    check(avoid_patterns<2, 'a'>({""}));
    DFA<2> even_length{{{1, 1}, {0, 0}}, {true, false}, 0};
    check(intersect(avoid, even_length));
    auto example = kth_word(avoid_patterns<2, 'a'>({"aa"}), 3, 1);
    assert(example == optional<vector<int>>({0, 1, 1}));
    mt19937 rng(284);
    for (int tc = 0; tc < 500; ++tc) {
        int s = 1 + rng() % 8;
        DFA<2> a{vector<array<int, 2>>(s), vector<char>(s), (int)(rng() % (s + 1)) - 1};
        for (int v = 0; v < s; ++v) {
            a.accept[v] = rng() % 2;
            for (int& to : a.next[v]) to = (int)(rng() % (s + 1)) - 1;
        }
        check(a);
    }
    for (int tc = 0; tc < 50; ++tc) {
        int s = 1 + rng() % 6;
        DFA<3> a{vector<array<int, 3>>(s), vector<char>(s), (int)(rng() % s)};
        for (int v = 0; v < s; ++v) {
            a.accept[v] = rng() % 2;
            for (int& to : a.next[v]) to = (int)(rng() % (s + 1)) - 1;
        }
        check(a, 6);
    }
}
