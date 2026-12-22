#ifndef FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_LINKS_CPP
#define FIRIEXP_LIBRARY_STRING_TRIE_AHOCORASICK_LINKS_CPP

#include "ahocorasick.cpp"

namespace aho_links_detail {
template<int W, int start>
int label(unsigned char c) {
    int k = int(c) - start;
    assert(0 <= k && k < W);
    return k;
}

template<int W, int start>
class SparseLinks {
    static constexpr int dense_limit = (1UL << 18) / W;
    array<int, W> root{};
    vector<array<int, W>> rows;

    int find_child(int y, int c) const {
        while (y && v[y].c != c) y = v[y].sibling;
        return y;
    }

    int advance(int x, int c) const {
        while (x > 0) {
            int y = v[x].child;
            if (y < 0) return rows[-y][c];
            y = find_child(y, c);
            if (y) return y;
            x = v[x].fail;
        }
        return root[c];
    }

    int extend(int x, const string &s, size_t pos) {
        size_t len = s.size() - pos;
        assert(len <= size_t(numeric_limits<int>::max()) - v.size());
        if (len >= 128) {
            size_t n = v.size() + len;
            if (n > v.capacity()) v.reserve(max(n, 2 * v.size()));
            if (rows.size() <= dense_limit && n > rows.capacity())
                rows.reserve(min(size_t(2 * dense_limit + 1), max(n, 2 * rows.size())));
        }
        if (rows.empty()) rows.emplace_back();
        for (; pos < s.size(); ++pos) {
            int c = label<W, start>(s[pos]);
            int y = v.size();
            v.push_back({x, c, 0, v[x].child, 0});
            v[x].child = y;
            if (!x) root[c] = y;
            else if (x <= dense_limit) rows[x][c] = y;
            else if (v[x].insertion_row()) rows[v[x].insertion_row()][c] = y;
            else if (v[y].sibling && rows.size() <= dense_limit * 2) {
                v[x].insertion_row() = rows.size();
                rows.emplace_back();
                for (int z = y; z; z = v[z].sibling) rows.back()[v[z].c] = z;
            }
            if (y <= dense_limit) rows.emplace_back();
            x = y;
        }
        return x;
    }

    int descend(int x, const string &s) {
        size_t i = 1;
        if (v.size() - 1 <= dense_limit) {
            while (i < s.size()) {
                int y = rows[x][label<W, start>(s[i])];
                if (!y) return extend(x, s, i);
                x = y;
                ++i;
            }
        } else {
            while (i < s.size()) {
                int k = label<W, start>(s[i]);
                int t = x <= dense_limit ? x : v[x].insertion_row();
                int y = t ? rows[t][k] : find_child(v[x].child, k);
                if (!y) return extend(x, s, i);
                x = y;
                ++i;
            }
        }
        return x;
    }

public:
    struct Node {
        int parent, c, child, sibling, fail;
        int &insertion_row() { return fail; }
    };

    vector<Node> v = {{-1, -1, 0, 0, -1}};
    vector<int> ord;

    int add(const string &s) {
        if (s.empty()) return 0;
        int c = label<W, start>(s[0]);
        int x = root[c];
        if (!x) return extend(0, s, 0);
        if (s.size() == 1) return x;
        return descend(x, s);
    }

    void build() {
        ord.reserve(v.size());
        ord.push_back(0);
        for (int y : root) if (y) {
            v[y].fail = 0;
            ord.push_back(y);
        }
        size_t i = 1;
        for (; i < rows.size(); ++i) {
            assert(i < ord.size());
            Node &p = v[ord[i]];
            auto &row = rows[i];
            row = p.fail ? rows[-v[p.fail].child] : root;
            for (int y = p.child; y; y = v[y].sibling) {
                int c = v[y].c;
                v[y].fail = row[c];
                row[c] = y;
                ord.push_back(y);
            }
            p.child = -int(i);
        }
        for (; i < ord.size(); ++i) {
            const Node &p = v[ord[i]];
            for (int y = p.child; y; y = v[y].sibling) {
                v[y].fail = advance(p.fail, v[y].c);
                ord.push_back(y);
            }
        }
        vector<array<int, W>>().swap(rows);
    }
};
}

template<int W, int start>
class AhoCorasickLinks {
    static_assert(0 < W && W <= 256 && 0 <= start && start <= 256 - W);
    static constexpr bool dense = W <= 16;
    conditional_t<dense, AhoCorasick<W, 0>, aho_links_detail::SparseLinks<W, start>> tree;

public:
    int size() const { return tree.v.size(); }

    void reserve(int n) {
        assert(n >= 0);
        tree.v.reserve(n);
    }

    int add(const string &s) {
        assert(tree.ord.empty());
        if constexpr (dense) {
            int x = 0;
            for (char ch : s) {
                int c = aho_links_detail::label<W, start>(ch);
                int y = tree.v[x].to[c];
                if (!y) {
                    assert(size() < numeric_limits<int>::max());
                    tree.v[x].to[c] = y = size();
                    tree.v.emplace_back();
                    tree.v[y].val = x;
                }
                x = y;
            }
            return x;
        } else {
            return tree.add(s);
        }
    }

    void build() {
        assert(tree.ord.empty());
        tree.build();
    }

    int parent(int x) const {
        assert(0 <= x && x < size());
        if constexpr (dense) return x ? tree.v[x].val : -1;
        else return tree.v[x].parent;
    }

    int fail(int x) const {
        assert(!tree.ord.empty() && 0 <= x && x < size());
        return tree.v[x].fail;
    }

    const vector<int> &order() const {
        assert(!tree.ord.empty());
        return tree.ord;
    }
};

#endif

/**
 * @brief Aho-Corasick 法の親と failure link
 */
