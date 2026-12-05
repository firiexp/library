#ifndef FIRIEXP_LIBRARY_STRING_TRIE_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_CPP

template<int W, class F>
struct MappedTrie {
    struct Node {
        array<int, W> nxt;
        vector<int> idxs;
        int id = -1;
        Node() { nxt.fill(-1); }
    };
    vector<Node> v;
    F f;
    explicit MappedTrie(F f = F{}) : v(1), f(f) {}

    int add(string_view s, int x) {
        int cur = 0;
        for (auto &&i : s) {
            int k = f(i);
            if(~v[cur].nxt[k]){
                cur = v[cur].nxt[k];
                continue;
            }
            int npos = v.size();
            v[cur].nxt[k] = npos;
            v.emplace_back();
            cur = npos;
        }
        v[cur].id = x;
        v[cur].idxs.emplace_back(x);
        return cur;
    }

    int find(string_view s) const {
        int cur = 0;
        for (auto &&i : s) {
            int k = f(i);
            if(v[cur].nxt[k] < 0) return -1;
            cur = v[cur].nxt[k];
        }
        return cur;
    }
    int find(int cur, char c) const { return v[cur].nxt[f(c)]; }
    int id(int cur) const { return cur < 0 ? -1 : v[cur].id; }

    const vector<int>& idxs(int cur) const {
        static const vector<int> empty;
        return cur < 0 ? empty : v[cur].idxs;
    }

    struct PrefixIntervals {
        vector<int> order;
        vector<pair<int, int>> range;
    };

    PrefixIntervals prefix_intervals() const {
        PrefixIntervals result;
        result.range.resize(v.size());
        vector<pair<int, int>> stack{{0, 0}};
        while (!stack.empty()) {
            int node = stack.back().first;
            int& next = stack.back().second;
            if (next == 0) {
                result.range[node].first = result.order.size();
                result.order.insert(result.order.end(), v[node].idxs.begin(), v[node].idxs.end());
            }
            while (next < W && v[node].nxt[next] == -1) ++next;
            if (next == W) {
                result.range[node].second = result.order.size();
                stack.pop_back();
            } else {
                int child = v[node].nxt[next++];
                stack.emplace_back(child, 0);
            }
        }
        return result;
    }
};

namespace trie_detail {
    template<char start>
    struct AlphabetIndex {
        int operator()(char c) const {
            return static_cast<unsigned char>(c) - static_cast<unsigned char>(start);
        }
    };
}

template<int W = 26, char start = 'a'>
using Trie = MappedTrie<W, trie_detail::AlphabetIndex<start>>;

/**
 * @brief Trie 木
 */

#endif
