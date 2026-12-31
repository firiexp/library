#ifndef FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_LINKS_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_LINKS_CPP

namespace aho_detail {
template<int W, int start, bool Links>
class Trie {
    static_assert(0 < W && W <= 256 && 0 <= start && start <= 256 - W);
    static constexpr bool tiny = W <= 4;
    static constexpr int limit = W <= 32 ? 3 : 8;
    static constexpr int prefix = (1 << 18) / W;
    using Row = array<int, W>;
    struct Branch {
        int to[limit]{};
        unsigned char key[limit]{}, n = 0;

        int get(int c) const {
            int y = 0;
            for (int i = 0; i < limit; ++i) y |= -int(key[i] == c) & to[i];
            return y;
        }

        void set(int c, int y) {
            key[n] = c;
            to[n++] = y;
        }
    };
    vector<Branch> branches;
    vector<Row> rows = vector<Row>(tiny ? 0 : 1);

    static int code(unsigned char ch) {
        int c = int(ch) - start;
        assert(0 <= c && c < W);
        return c;
    }

    int find(int x, int e, int c) const {
        if (e < 0) return rows[~e][c];
        if (e <= W) return e == c + 1 ? x + 1 : 0;
        return branches[e - W - 1].get(c);
    }

    int follow(int x, int c) const {
        for (;;) {
            int e = v[x].child;
            if (e < 0) {
                int y = rows[~e][c];
                if (!Links || y >= 0) return y;
                x = -y;
            } else {
                int y = find(x, e, c);
                if (y) return y;
                x = v[x].fail;
            }
        }
    }

    void attach(int x, int c) {
        int y = size();
        int &e = v[x].child;
        if (x <= prefix) rows[x][c] = y;
        else if (x + 1 == y) e = c + 1;
        else if (e < 0) rows[~e][c] = y;
        else {
            if (e <= W) {
                branches.emplace_back();
                if (e) branches.back().set(e - 1, x + 1);
                e = W + int(branches.size());
            }
            auto &b = branches[e - W - 1];
            if (b.n < limit) b.set(c, y);
            else {
                auto &row = rows.emplace_back();
                for (int i = 0; i < b.n; ++i) row[b.key[i]] = b.to[i];
                row[c] = y;
                e = -int(rows.size());
            }
        }
    }

    int extend(int x, const string &s, size_t i) {
        size_t len = s.size() - i;
        assert(len <= size_t(numeric_limits<int>::max()) - v.size());
        attach(x, code(s[i]));
        if (len >= 128 && v.size() + len > v.capacity())
            v.reserve(max(v.size() + len, 2 * v.size()));
        int a = size(), last = a + int(len) - 1;
        v.resize(last + 1);
        if (a <= prefix) rows.resize(min(prefix, last) + 1);
        for (; a <= prefix && a < last; ++a) {
            rows[a][code(s[++i])] = a + 1;
            v[a].child = ~a;
            if constexpr (Links) v[a].val = x;
            x = a;
        }
        for (; a < last; ++a) {
            v[a] = {Links ? x : 0, code(s[++i]) + 1, 0};
            x = a;
        }
        if (last <= prefix) v[last].child = ~last;
        if constexpr (Links) v[last].val = x;
        return last;
    }

protected:
    struct Node {
        int val;
        conditional_t<tiny, Row, int> child;
        int fail;
    };
    vector<Node> v = vector<Node>(1);
    vector<int> ord;

    int size() const { return int(v.size()); }

    int add(const string &s, int x = 0) {
        assert(ord.empty() && 0 <= x && x < size());
        if constexpr (tiny) {
            for (char ch : s) {
                int c = code(ch), y = v[x].child[c];
                if (!y) {
                    assert(size() < numeric_limits<int>::max());
                    v[x].child[c] = y = size();
                    v.emplace_back();
                    if constexpr (Links) v[y].val = x;
                }
                x = y;
            }
        } else {
            size_t i = 0;
            if (!x) {
                if (s.empty()) return 0;
                x = rows[0][code(s[0])];
                if (!x) return extend(0, s, 0);
                if (s.size() == 1) return x;
                ++i;
            }
            for (; i < s.size() && x <= prefix; ++i) {
                int y = rows[x][code(s[i])];
                if (!y) return extend(x, s, i);
                x = y;
            }
            for (; i < s.size(); ++i) {
                int y = find(x, v[x].child, code(s[i]));
                if (!y) return extend(x, s, i);
                x = y;
            }
        }
        return x;
    }

    int transition(int x, int c) const {
        assert(!ord.empty() && 0 <= x && x < size() && 0 <= c && c < W);
        if constexpr (tiny) return v[x].child[c];
        else return x <= prefix ? rows[x][c] : follow(x, c);
    }

    void build() {
        assert(ord.empty());
        ord.resize(v.size());
        v[0].fail = -1;
        int pos = 1;
        vector<unsigned char> depth;
        if constexpr (!tiny && !Links) depth.resize(size());
        if constexpr (tiny) {
            for (int y : v[0].child) if (y) ord[pos++] = y;
        } else {
            v[0].child = -1;
            for (int y : rows[0]) if (y) ord[pos++] = y;
        }
        for (int i = 1; i < size(); ++i) {
            int x = ord[i], f = v[x].fail;
            auto complete = [&](Row &row, const Row &fallback) {
                for (int c = 0; c < W; ++c) {
                    if (row[c]) {
                        int z = fallback[c];
                        if constexpr (Links && !tiny) {
                            if (z < 0) z = follow(-z, c);
                        }
                        v[row[c]].fail = z;
                        ord[pos++] = row[c];
                    } else row[c] = fallback[c];
                }
            };
            if constexpr (tiny) {
                complete(v[x].child, v[f].child);
            } else {
                int &e = v[x].child;
                if constexpr (!Links) {
                    if (e >= 0 && depth[f] >= 16) {
                        auto &row = rows.emplace_back();
                        for (int c = 0; c < W; ++c) row[c] = find(x, e, c);
                        e = -int(rows.size());
                    }
                    if (e >= 0) depth[x] = depth[f] + 1;
                }
                auto visit = [&](int c, int y) {
                    v[y].fail = follow(f, c);
                    ord[pos++] = y;
                };
                if (e < 0) {
                    if (v[f].child < 0) complete(rows[~e], rows[~v[f].child]);
                    else {
                        auto &row = rows[~e];
                        for (int c = 0; c < W; ++c) {
                            if (row[c]) visit(c, row[c]);
                            else row[c] = Links ? -f : follow(f, c);
                        }
                    }
                } else if (e > W) {
                    const auto &b = branches[e - W - 1];
                    for (int j = 0; j < b.n; ++j) visit(b.key[j], b.to[j]);
                } else if (e) visit(e - 1, x + 1);
            }
        }
        assert(pos == size());
        if constexpr (Links) {
            vector<Row>().swap(rows);
            vector<Branch>().swap(branches);
        }
    }
};
}

template<int W, int start>
class AhoCorasickLinks : private aho_detail::Trie<W, start, true> {
    using Base = aho_detail::Trie<W, start, true>;
    using Base::v;
    using Base::ord;

public:
    using Base::size;
    using Base::build;

    void reserve(int n) {
        assert(n >= 0);
        v.reserve(n);
    }

    int add(const string &s) { return Base::add(s); }

    int parent(int x) const {
        assert(0 <= x && x < size());
        return x ? v[x].val : -1;
    }

    int fail(int x) const {
        assert(!ord.empty() && 0 <= x && x < size());
        return v[x].fail;
    }

    const vector<int> &order() const {
        assert(!ord.empty());
        return ord;
    }
};

#endif

/**
 * @brief Aho-Corasick 法の親と failure link
 */
