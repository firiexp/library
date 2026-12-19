#ifndef FIRIEXP_LIBRARY_STRING_AUTOMATON_KTH_WORD_CPP
#define FIRIEXP_LIBRARY_STRING_AUTOMATON_KTH_WORD_CPP

#include "dfa.cpp"

namespace kth_word_detail {

using Count = __uint128_t;

template<int W>
vector<Count> build(const DFA<W>& a, int n, unsigned long long max_rank) {
    assert(n >= 0);
    if (a.initial == -1) return {};
    size_t s = a.next.size(), layers = (size_t)n + 1;
    assert(s <= vector<Count>().max_size() / layers);
    Count cap = (Count)max_rank + 1;
    vector<Count> dp(layers * s);
    for (size_t v = 0; v < s; ++v) dp[v] = a.accept[v] ? 1 : 0;
    for (int len = 0; len < n; ++len) {
        size_t previous = (size_t)len * s, current = previous + s;
        for (size_t v = 0; v < s; ++v) {
            Count count = 0;
            for (int to : a.next[v]) if (to != -1) {
                count += dp[previous + to];
                if (count >= cap) {
                    count = cap;
                    break;
                }
            }
            dp[current + v] = count;
        }
    }
    return dp;
}

template<int W>
optional<vector<int>> restore(const DFA<W>& a, const vector<Count>& dp, int n, unsigned long long k) {
    if (a.initial == -1) return nullopt;
    size_t s = a.next.size();
    if (dp[(size_t)n * s + a.initial] <= (Count)k) return nullopt;
    vector<int> result;
    result.reserve(n);
    int v = a.initial;
    Count rank = k;
    for (int len = n; len > 0; --len) {
        for (int c = 0; c < W; ++c) {
            int to = a.next[v][c];
            if (to == -1) continue;
            Count count = dp[(size_t)(len - 1) * s + to];
            if (rank >= count) rank -= count;
            else {
                result.push_back(c);
                v = to;
                break;
            }
        }
    }
    return result;
}

inline optional<string> encode(const optional<vector<int>>& word, string_view alphabet) {
    if (!word) return nullopt;
    string text;
    text.reserve(word->size());
    for (int c : *word) text.push_back(alphabet[c]);
    return text;
}

}

template<int W>
optional<vector<int>> kth_word(const DFA<W>& a, int n, unsigned long long k) {
    auto dp = kth_word_detail::build(a, n, k);
    return kth_word_detail::restore(a, dp, n, k);
}

template<int W>
optional<string> kth_word(const DFA<W>& a, int n, unsigned long long k, string_view alphabet) {
    assert(alphabet.size() == W);
    return kth_word_detail::encode(kth_word(a, n, k), alphabet);
}

template<int W>
class DFAKthWord {
    DFA<W> automaton;
    int max_length;
    unsigned long long max_rank;
    vector<kth_word_detail::Count> dp;

public:
    DFAKthWord(const DFA<W>& a, int max_length, unsigned long long max_rank = ULLONG_MAX)
        : automaton(a), max_length(max_length), max_rank(max_rank),
          dp(kth_word_detail::build(automaton, max_length, max_rank)) {}

    optional<vector<int>> kth(int n, unsigned long long k) const {
        assert(0 <= n && n <= max_length && k <= max_rank);
        return kth_word_detail::restore(automaton, dp, n, k);
    }

    optional<string> kth(int n, unsigned long long k, string_view alphabet) const {
        assert(alphabet.size() == W);
        return kth_word_detail::encode(kth(n, k), alphabet);
    }
};

#endif

/**
 * @brief 有限オートマトンの辞書順k番目の文字列
 */
