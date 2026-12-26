#ifndef FIRIEXP_LIBRARY_STRING_AUTOMATON_SHORTEST_WORD_CPP
#define FIRIEXP_LIBRARY_STRING_AUTOMATON_SHORTEST_WORD_CPP

#include "../internal/dfa_table.cpp"

namespace shortest_word_detail {

template<class Word, int W, class Symbol>
optional<Word> find(const DFA<W>& a, Symbol symbol) {
    if (a.initial == -1) return nullopt;
    if (a.accept[a.initial]) return Word{};
    vector<int> parent(a.next.size(), -1), letter(a.next.size());
    vector<int> queue{a.initial};
    parent[a.initial] = a.initial;
    for (size_t i = 0; i < queue.size(); ++i) {
        int v = queue[i];
        for (int c = 0; c < W; ++c) {
            int to = a.next[v][c];
            if (to == -1 || parent[to] != -1) continue;
            parent[to] = v;
            letter[to] = c;
            if (a.accept[to]) {
                Word result;
                for (int u = to; u != a.initial; u = parent[u]) result.push_back(symbol(letter[u]));
                reverse(result.begin(), result.end());
                return result;
            }
            queue.push_back(to);
        }
    }
    return nullopt;
}

}

template<int W>
optional<vector<int>> shortest_word(const DFA<W>& a) {
    return shortest_word_detail::find<vector<int>>(a, [](int c) { return c; });
}

template<int W>
optional<string> shortest_word(const DFA<W>& a, string_view alphabet) {
    assert(alphabet.size() == W);
    return shortest_word_detail::find<string>(a, [alphabet](int c) { return alphabet[c]; });
}

#endif

/**
 * @brief 有限オートマトンの最短受理文字列
 */
