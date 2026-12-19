#ifndef FIRIEXP_LIBRARY_STRING_TRIE_TRIE_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_TRIE_CPP

template<int W, class F>
struct MappedTrie {
    using ChildMask = conditional_t<(W <= 32), unsigned int, unsigned long long>;
    struct Mask { ChildMask children = 0; };
    struct NoMask {};
    struct Node : conditional_t<(W <= 64), Mask, NoMask> {
        array<int, W> nxt;
        int head = -1;
        Node() { nxt.fill(-1); }
    };
    vector<Node> v;
private:
    struct Entry { int value, next; };
    vector<Entry> entries;

    void append_ids(int entry, vector<int>& ids) const {
        auto first = ids.size();
        for (; entry != -1; entry = entries[entry].next) ids.push_back(entries[entry].value);
        reverse(ids.begin() + first, ids.end());
    }

public:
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
            v.emplace_back();
            v[cur].nxt[k] = npos;
            if constexpr (W <= 64) v[cur].children |= ChildMask{1} << k;
            cur = npos;
        }
        int entry = entries.size();
        entries.push_back({x, v[cur].head});
        v[cur].head = entry;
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
    int id(int cur) const {
        int entry = cur < 0 ? -1 : v[cur].head;
        return entry == -1 ? -1 : entries[entry].value;
    }

    vector<int> idxs(int cur) const {
        vector<int> ids;
        if (cur >= 0 && v[cur].head != -1) append_ids(v[cur].head, ids);
        return ids;
    }

    struct PrefixIntervals {
        vector<int> order;
        vector<pair<int, int>> range;
    };

    PrefixIntervals prefix_intervals() const {
        PrefixIntervals result;
        result.range.resize(v.size());
        result.order.reserve(entries.size());
        using Cursor = conditional_t<(W <= 64), ChildMask, int>;
        vector<pair<int, Cursor>> stack;
        auto enter = [&](int node) {
            result.range[node].first = result.order.size();
            if (v[node].head != -1) append_ids(v[node].head, result.order);
            if constexpr (W <= 64) stack.emplace_back(node, v[node].children);
            else stack.emplace_back(node, 0);
        };
        enter(0);
        while (!stack.empty()) {
            auto& [node, next] = stack.back();
            if constexpr (W <= 64) {
                if (next != 0) {
                    int k;
                    if constexpr (W <= 32) k = __builtin_ctz(next);
                    else k = __builtin_ctzll(next);
                    next &= next - 1;
                    enter(v[node].nxt[k]);
                    continue;
                }
            } else {
                while (next < W && v[node].nxt[next] == -1) ++next;
                if (next < W) {
                    enter(v[node].nxt[next++]);
                    continue;
                }
            }
            result.range[node].second = result.order.size();
            stack.pop_back();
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
