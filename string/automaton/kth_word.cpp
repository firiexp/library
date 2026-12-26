#ifndef FIRIEXP_LIBRARY_STRING_AUTOMATON_KTH_WORD_CPP
#define FIRIEXP_LIBRARY_STRING_AUTOMATON_KTH_WORD_CPP

#include "../internal/dfa_table.cpp"

namespace kth_word_detail {

using Count = unsigned long long;
static_assert(numeric_limits<Count>::digits == 64);

struct Table {
    vector<Count> initial;
    vector<vector<Count>> extra;
    size_t states = 0, stride = 0;
    unsigned shift = 0, mask = 0;
    int first = 0, period = 0;

    const Count* row(unsigned i) const {
        unsigned b = i >> shift;
        return (b ? extra[b - 1] : initial).data() + (i & mask) * stride;
    }

    bool overflow(const Count* p, size_t v) const {
        return stride > states && (p[states + (v >> 6)] >> (v & 63) & 1);
    }
};

template<int W>
Table build(const DFA<W>& a, int n, unsigned long long max_rank) {
    assert(n >= 0);
    if (a.initial == -1) return {};
    size_t s = a.next.size();
    Table dp;
    size_t width = s + (max_rank == ULLONG_MAX ? (s + 63) / 64 : 0);
    dp.states = s;
    dp.stride = width;
    while ((width << dp.shift) < 2048 && (1u << dp.shift) <= unsigned(n)) ++dp.shift;
    dp.mask = (1u << dp.shift) - 1;
    dp.initial = vector<Count>(width * min(unsigned(n) + 1, dp.mask + 1));
    auto initial = dp.initial.data();
    fill(initial + s, initial + width, 0);
    for (size_t v = 0; v < s; ++v) initial[v] = a.accept[v] ? 1 : 0;
    const Count* previous = initial;
    Count* current = initial;
    int anchor = 0;
    auto saved = previous;
    for (int len = 0; len < n; ++len) {
        int i = len + 1;
        if ((i & dp.mask) == 0) {
            auto& block = dp.extra.emplace_back(width * min(unsigned(n - i) + 1, dp.mask + 1));
            current = block.data();
            previous = dp.row(len);
            saved = dp.row(anchor);
        } else current += width;
        fill(current + s, current + width, 0);
        for (size_t v = 0; v < s; ++v) {
            Count count = 0;
            for (int to : a.next[v]) if (to != -1) {
                Count x = previous[to];
                if (x > max_rank - count || (x == ULLONG_MAX && dp.overflow(previous, to))) {
                    if (max_rank == ULLONG_MAX) {
                        current[s + (v >> 6)] |= 1ULL << (v & 63);
                        count = ULLONG_MAX;
                    } else count = max_rank + 1;
                    break;
                }
                count += x;
            }
            current[v] = count;
        }
        if (n > 64 && current[0] == saved[0] && equal(current, current + width, saved)) {
            dp.first = anchor;
            dp.period = i - anchor;
            break;
        }
        if ((i & (i - 1)) == 0) {
            anchor = i;
            saved = current;
        }
        previous = current;
    }
    return dp;
}

template<int W>
optional<vector<int>> restore(const DFA<W>& a, const Table& dp, int n, unsigned long long k) {
    if (a.initial == -1) return nullopt;
    int row = n;
    if (dp.period && n >= dp.first) row = dp.first + (n - dp.first) % dp.period;
    auto top = dp.row(row);
    if (top[a.initial] <= k && !(k == ULLONG_MAX && dp.overflow(top, a.initial))) return nullopt;
    vector<int> result(n);
    int offset = 0, v = a.initial;
    Count rank = k;
    auto append = [&](const Count* counts) {
        for (int c = 0; c < W; ++c) {
            int to = a.next[v][c];
            if (to == -1) continue;
            Count count = counts[to];
            if (rank < count || (rank == ULLONG_MAX && dp.overflow(counts, to))) {
                result[offset++] = c;
                v = to;
                return;
            }
            rank -= count;
        }
    };
    if (dp.period == 1 && n > dp.first) {
        auto counts = dp.row(dp.first);
        while (n > dp.first) {
            append(counts);
            --n;
        }
    }
    while (n > 0) {
        if (dp.period && row == dp.first && n > dp.first) row += dp.period;
        int begin = (row - 1) & ~dp.mask;
        if (row < n) begin = max(begin, dp.first);
        auto counts = dp.row(begin);
        int steps = row - begin;
        assert(steps > 0);
        n -= steps;
        row = begin;
        for (int i = steps; i > 0; --i) append(counts + (i - 1) * dp.stride);
    }
    assert(offset == int(result.size()));
    return result;
}

template<int W>
optional<vector<int>> single_state(const DFA<W>& a, int n, Count k) {
    assert(a.next.size() == 1 && n > 0);
    if (a.initial < 0 || !a.accept[0]) return nullopt;
    array<int, W> digits;
    int base = 0;
    for (int c = 0; c < W; ++c) if (a.next[0][c] != -1) digits[base++] = c;
    if (!base) return nullopt;
    if (base == 1) {
        if (k) return nullopt;
        return vector<int>(n, digits[0]);
    }
    array<int, numeric_limits<Count>::digits> suffix;
    int length = 0;
    while (k) {
        if (length == n) return nullopt;
        suffix[length++] = digits[base == 2 ? k & 1 : k % base];
        k = base == 2 ? k >> 1 : k / base;
    }
    vector<int> word(n, digits[0]);
    copy_n(suffix.begin(), length, word.rbegin());
    return word;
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
    assert(n >= 0);
    if constexpr (W <= 256) {
        if (n && a.next.size() == 1) return kth_word_detail::single_state(a, n, k);
    }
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
    kth_word_detail::Table dp;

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
