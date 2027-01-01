#ifndef FIRIEXP_LIBRARY_STRING_TRIE_ACTIVE_PATTERN_MATCHER_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_ACTIVE_PATTERN_MATCHER_CPP

#include "ahocorasick.cpp"
#include "../../datastructure/segmenttree/binaryindexedtree.cpp"

template<int W, int start>
class ActivePatternMatcher {
    using Sum = unsigned long long;
    AhoCorasick<W, start> aho;
    vector<int> terminal, end;
    vector<long long> weight;
    BIT<Sum> bit;

public:
    explicit ActivePatternMatcher(const vector<string> &patterns) : weight(patterns.size()), bit(0) {
        terminal.reserve(patterns.size());
        for (const auto &pattern : patterns) terminal.push_back(aho.add(pattern));
        aho.build();
        int n = aho.v.size();
        end.resize(n);
        vector<int> size(n, 1);
        for (int i = n - 1; i > 0; --i) {
            int v = aho.ord[i];
            size[aho.v[v].fail] += size[v];
        }
        end[0] = 1;
        for (int i = 1; i < n; ++i) {
            int v = aho.ord[i], p = aho.v[v].fail;
            aho.v[v].val = end[p];
            end[p] += size[v];
            end[v] = aho.v[v].val + 1;
        }
        assert(end[0] == n);
        bit = BIT<Sum>(n);
    }

    void set_weight(int id, long long value) {
        assert(0 <= id && id < (int)terminal.size());
        Sum delta = Sum(value) - Sum(weight[id]);
        weight[id] = value;
        int v = terminal[id];
        bit.add_difference(aho.v[v].val, end[v], delta);
    }

    long long query(const string &text) const {
        int state = 0;
        Sum answer;
        if (text.size() >= aho.v.size() + weight.size()) {
            vector<Sum> total(aho.v.size());
            for (size_t i = 0; i < weight.size(); ++i) total[terminal[i]] += weight[i];
            for (int x : aho.ord) if (x) total[x] += total[aho.v[x].fail];
            answer = total[0];
            for (char c : text) {
                state = aho.next(state, c);
                answer += total[state];
            }
        } else {
            answer = bit.sum(1);
            for (char c : text) {
                state = aho.next(state, c);
                answer += bit.sum(aho.v[state].val + 1);
            }
        }
        if (answer <= Sum(numeric_limits<long long>::max())) return static_cast<long long>(answer);
        return -1 - static_cast<long long>(~answer);
    }
};

#endif

/**
 * @brief 重み更新付きパターン照合
 */
