#ifndef FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_CPP

#include "ahocorasick_links.cpp"

template<int W, int start>
class AhoCorasick : private aho_detail::Trie<W, start, false> {
    using Base = aho_detail::Trie<W, start, false>;

public:
    using typename Base::Node;
    using Base::v;
    using Base::ord;
    using Base::add;
    using Base::build;

    int next(int x, char c) const {
        return Base::transition(x, int(static_cast<unsigned char>(c)) - start);
    }

    vector<long long> occurrence_counts(const string &text) const {
        assert(!ord.empty());
        vector<long long> counts(v.size());
        counts[0] = 1;
        int state = 0;
        for (char c : text) {
            state = next(state, c);
            ++counts[state];
        }
        for (int i = int(ord.size()) - 1; i > 0; --i) {
            int x = ord[i];
            counts[v[x].fail] += counts[x];
        }
        return counts;
    }
};

#endif

/**
 * @brief Aho-Corasick法
 */
