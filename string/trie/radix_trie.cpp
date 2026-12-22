#ifndef FIRIEXP_LIBRARY_STRING_TRIE_RADIX_TRIE_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_RADIX_TRIE_CPP

template<int W = 26, char start = 'a'>
class RadixTrie {
    static_assert(W > 0 && W <= 256 - static_cast<unsigned char>(start));
    static constexpr int first_column = W <= 4 ? 2 : 3;
    static constexpr int direct = W <= 2 ? 8 : 2;
    static constexpr size_t limit = numeric_limits<int>::max();
    struct Path { int begin, end, to; };
    array<int, W> column{};
    int width = first_column;
    vector<int> table;
    vector<Path> paths;
    vector<char> text;

    static int index(char c) {
        int k = static_cast<unsigned char>(c) - static_cast<unsigned char>(start);
        assert(0 <= k && k < W);
        return k;
    }

    unsigned key(char c) const {
        if constexpr (W <= 4) return index(c) + 2;
        return column[index(c)];
    }

    int make_node() {
        assert(table.size() <= limit - width);
        int v = table.size();
        size_t n = table.size() + width;
        if (n > table.capacity()) table.reserve(min(limit, 2 * n));
        table.resize(n);
        table[v] = -1;
        return v;
    }

    void connect(int v, unsigned k, int l, int r, int to) {
        if (r - l > direct) {
            assert(paths.size() < limit);
            paths.push_back({l, r, to});
            table[v + k] = -int(paths.size());
        } else {
            for (; l < r; ++l) {
                int u = make_node();
                table[v + k] = u;
                v = u;
                k = key(text[l]);
            }
            table[v + k] = to;
        }
    }

    int insert(string_view s, size_t dense) {
        int v = 0;
        for (size_t i = 0; i < s.size();) {
            unsigned k = key(s[i++]);
            int u = table[v + k];
            if (u > 0) {
                v = u;
            } else if (u == 0) {
                u = make_node();
                if (s.size() - i > direct && i >= dense) {
                    assert(s.size() - i <= limit - text.size());
                    int l = text.size();
                    size_t end = text.size() + (s.size() - i);
                    if (end > text.capacity()) text.reserve(min(limit, 2 * end));
                    text.insert(text.end(), s.begin() + i, s.end());
                    connect(v, k, l, text.size(), u);
                    return u;
                }
                table[v + k] = u;
                v = u;
            } else {
                Path p = paths[-u - 1];
                int j = p.begin;
                while (j < p.end && i < s.size() && text[j] == s[i]) {
                    ++j;
                    ++i;
                }
                if (j == p.end) {
                    v = p.to;
                } else {
                    int mid = make_node();
                    connect(v, k, p.begin, j, mid);
                    connect(mid, key(text[j]), j + 1, p.end, p.to);
                    v = mid;
                }
            }
        }
        return v;
    }

public:
    vector<int> order;

    template<class Word>
    explicit RadixTrie(const vector<Word>& words) : order(words.size()) {
        assert(words.size() <= limit);
        size_t total_len = 0, max_len = 0;
        if constexpr (W <= 4) {
            width = W + first_column;
            for (string_view s : words) {
                total_len += s.size();
                max_len = max(max_len, s.size());
            }
        } else {
            for (string_view s : words) {
                total_len += s.size();
                max_len = max(max_len, s.size());
                for (char c : s) column[index(c)] = 1;
            }
            for (int& x : column) x = x ? width++ : 2;
        }
        if (words.empty()) {
            table.resize(width);
            return;
        }
        size_t dense = 1;
        size_t alphabet = width - first_column;
        if (alphabet > 1) {
            for (size_t m = words.size(); m >= alphabet; m /= alphabet) ++dense;
        }
        size_t node_limit = min(total_len < limit ? total_len + 1 : limit, limit / width);
        size_t tree_nodes = 1, layer = 1;
        for (size_t d = 0; d < max_len && tree_nodes < node_limit; ++d) {
            if (!alphabet || layer > (node_limit - tree_nodes) / alphabet) {
                tree_nodes = node_limit;
                break;
            }
            layer *= alphabet;
            tree_nodes += layer;
        }
        size_t factor = W <= 4 ? 4 : 2;
        size_t max_reserve = max(size_t(1), (size_t(1) << 23) / width);
        size_t by_words = words.size() <= limit / factor ? words.size() * factor : limit;
        size_t est = min(tree_nodes, min(max_reserve, by_words));
        table.reserve(max(size_t(width), est * width));
        make_node();
        int n = words.size();
        vector<int> next(n);
        for (int i = n - 1; i >= 0; --i) {
            int v = insert(words[i], dense);
            next[i] = table[v];
            table[v] = i;
        }
        vector<int> stack{0};
        int p = 0;
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            if (v < 0) {
                table[-v] = p;
                continue;
            }
            int id = table[v];
            table[v] = p;
            for (; id != -1; id = next[id]) order[p++] = id;
            stack.push_back(-v - 1);
            for (int k = width - 1; k >= first_column; --k) {
                int u = table[v + k];
                if (u) stack.push_back(u > 0 ? u : paths[-u - 1].to);
            }
        }
    }

    pair<int, int> range(string_view s) const {
        int v = 0;
        for (size_t i = 0; i < s.size();) {
            v = table[v + key(s[i++])];
            if (v > 0) continue;
            if (!v) return {};
            const Path& p = paths[-v - 1];
            size_t k = min(s.size() - i, size_t(p.end - p.begin));
            if (k && (s[i] != text[p.begin] ||
                      s.substr(i, k) != string_view(text.data() + p.begin, k))) return {};
            i += k;
            v = p.to;
        }
        return {table[v], table[v + 1]};
    }
};

/**
 * @brief 基数木による接頭辞検索
 */

#endif
