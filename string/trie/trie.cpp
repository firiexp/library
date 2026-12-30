#ifndef FIRIEXP_LIBRARY_STRING_TRIE_TRIE_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_TRIE_CPP

template<int W, class F>
struct MappedTrie {
    static_assert(W > 0);
    vector<int> v;
private:
    vector<int> heads;
    struct Entry { int value, next; };
    inline static constexpr int direct = 32, width = 4;
    struct Sparse {
        int n = 0, child[width];
        unsigned char key[width];
    };
    using Fork = conditional_t<(W <= direct), array<int, min(W, direct)>,
        conditional_t<(W <= 256), Sparse, map<int, int>>>;
    vector<array<int, min(W, 256)>> blocks;
    vector<Fork> forks;
    vector<Entry> entries;

    int key(char c) const {
        int k = f(c);
        assert(0 <= k && k < W);
        return k;
    }

    int step(int u, int k) const {
        int code = v[u];
        if constexpr (W == 2) {
            if (code >= 0) return ((code ^ k) & 1) ? code >> 1 : u + 1;
            if (code == -1) return 0;
        } else if (code >= -1) return k == code ? u + 1 : 0;
        const auto &row = forks[-code - 2];
        if constexpr (W <= direct) return row[k];
        else if constexpr (W <= 256) {
            if (row.n < 0) return blocks[~row.n][k];
            for (int i = 0; i < row.n; ++i) if (row.key[i] == k) return row.child[i];
            return 0;
        } else {
            auto it = row.find(k);
            return it == row.end() ? 0 : it->second;
        }
    }

    void connect(Fork &row, int k, int x) {
        if constexpr (W > direct && W <= 256) {
            if (row.n == width) {
                auto &full = blocks.emplace_back();
                for (int i = 0; i < width; ++i) full[row.key[i]] = row.child[i];
                row.n = -int(blocks.size());
            }
            if (row.n < 0) blocks[~row.n][k] = x;
            else {
                int i = row.n++;
                while (i && row.key[i - 1] > k) {
                    row.key[i] = row.key[i - 1];
                    row.child[i] = row.child[i - 1];
                    --i;
                }
                row.key[i] = k;
                row.child[i] = x;
            }
        } else row[k] = x;
    }

    void append_ids(int entry, vector<int> &ids) const {
        auto first = ids.size();
        for (; entry != -1; entry = entries[entry].next) ids.push_back(entries[entry].value);
        reverse(ids.begin() + first, ids.end());
    }

    template<class Visit>
    void children(int code, Visit visit) const {
        const auto &row = forks[-code - 2];
        if constexpr (W <= direct) {
            for (int i = W - 1; i >= 0; --i) if (row[i]) visit(row[i]);
        } else if constexpr (W <= 256) {
            if (row.n < 0) {
                const auto &b = blocks[~row.n];
                for (int i = W - 1; i >= 0; --i) if (b[i]) visit(b[i]);
            } else for (int i = row.n - 1; i >= 0; --i) visit(row.child[i]);
        } else {
            for (auto it = row.rbegin(); it != row.rend(); ++it) visit(it->second);
        }
    }

public:
    F f;
    explicit MappedTrie(F f = F{}) : v(1, -1), heads(1, -1), f(f) {}

    int add(string_view s, int x) {
        constexpr size_t limit = numeric_limits<int>::max();
        int cur = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            int k = key(s[i]);
            int next = step(cur, k);
            if (next) {
                cur = next;
                continue;
            }
            assert(s.size() - i <= limit - v.size());
            int &code = v[cur];
            if (code == -1 && cur + 1 == int(v.size())) code = k;
            else if (W == 2 && code >= 0 && v.size() <= limit / 2) code |= int(v.size()) << 1;
            else {
                if (code >= -1) {
                    forks.emplace_back();
                    if (code >= 0) connect(forks.back(), code, cur + 1);
                    code = -int(forks.size()) - 1;
                }
                connect(forks[-code - 2], k, int(v.size()));
            }
            size_t n = v.size() + (s.size() - i);
            if (n > v.capacity()) {
                size_t cap = min(limit, max(n, v.size() * 2));
                v.reserve(cap);
                heads.reserve(cap);
            }
            while (++i < s.size()) v.push_back(key(s[i]));
            v.push_back(-1);
            heads.resize(n, -1);
            cur = int(n) - 1;
            break;
        }
        assert(entries.size() < limit);
        entries.push_back({x, heads[cur]});
        heads[cur] = int(entries.size()) - 1;
        return cur;
    }

    int find(string_view s) const {
        int u = 0;
        for (char c : s) {
            u = step(u, key(c));
            if (!u) return -1;
        }
        return u;
    }

    int find(int cur, char c) const {
        assert(0 <= cur && cur < int(v.size()));
        int child = step(cur, key(c));
        return child ? child : -1;
    }

    int id(int cur) const {
        assert(cur < int(v.size()));
        int entry = cur < 0 ? -1 : heads[cur];
        return entry == -1 ? -1 : entries[entry].value;
    }

    vector<int> idxs(int cur) const {
        assert(cur < int(v.size()));
        vector<int> ids;
        if (cur >= 0 && heads[cur] != -1) append_ids(heads[cur], ids);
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
        vector<pair<int, int>> stack{{0, 0}};
        while (!stack.empty()) {
            auto [u, l] = stack.back();
            stack.pop_back();
            if (u >= 0) {
                while (true) {
                    result.range[u].first = int(result.order.size());
                    if (heads[u] != -1) append_ids(heads[u], result.order);
                    if (v[u] < 0 || (W == 2 && v[u] >= 2)) break;
                    ++u;
                }
                if (W == 2 && v[u] >= 2) {
                    stack.emplace_back(~u, l);
                    int a = v[u] >> 1, b = u + 1;
                    if (v[u] & 1) swap(a, b);
                    stack.emplace_back(a, a);
                    stack.emplace_back(b, b);
                    continue;
                }
                if (v[u] < -1) {
                    stack.emplace_back(~u, l);
                    children(v[u], [&](int x) { stack.emplace_back(x, x); });
                    continue;
                }
            } else u = ~u;
            for (int i = l; i <= u; ++i) result.range[i].second = int(result.order.size());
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
