#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_CPP

namespace palindromic_tree_detail {
struct Partitions {
    vector<int> count, prev;
};

template<int W, int start, bool parent_only, bool partition>
struct Tree {
    static_assert(0 < W && W <= 256 && 0 <= start && start <= 256 - W);
    static constexpr bool sparse = (parent_only || partition) && W > 8;
    static constexpr int row_limit = (1UL << 18) / W;

    struct Children {
        int next[W];
        Children() { fill(next, next + W, -1); }
    };

    struct SparseEdges {
        int head = 0, sibling = 0;
    };

    using Edges = conditional_t<sparse, SparseEdges, Children>;

    struct WithParent: Edges {
        int parent = -1;
    };

    struct Length {
        int link, len;
        Length(int link, int len, int) : link(link), len(len) {}
    };

    struct Position: Length {
        int first_pos;
        Position(int link, int len, int pos) : Length(link, len, pos), first_pos(pos) {}
    };

    struct Occurrence: Position {
        int occ = 0;
        using Position::Position;
    };

    using Info = conditional_t<partition, conditional_t<sparse, Position, Length>, Occurrence>;

    struct Node: conditional_t<parent_only, WithParent, Edges>, Info {
        using Info::Info;
    };

    vector<Node> nodes;
    string s;
    int last = 1;

    Tree() {
        nodes.reserve(2);
        nodes.emplace_back(0, -1, -1);
        nodes.emplace_back(0, 0, -1);
    }

    static int ord(unsigned char c) {
        int k = int(c) - start;
        assert(0 <= k && k < W);
        return k;
    }

protected:
    struct Series {
        int link, shortest, prev;
    };

private:
    struct NoRows {};
    conditional_t<sparse, vector<array<int, W>>, NoRows> rows;

    int suffix_link(int v, int pos, char ch, const Series *series) const {
        while (v > 1) {
            int j = pos - 1 - nodes[v].len;
            if (j >= 0 && s[j] == ch) return v;
            int u = nodes[v].link;
            if constexpr (partition) {
                if (u != series[v].link && s[pos - 1 - nodes[u].len] == ch) return u;
                u = series[v].link;
            }
            v = u;
        }
        return v && pos && s[pos - 1] == ch;
    }

    int transition(int v, int c) const {
        if constexpr (sparse) {
            if (v < row_limit) return rows[v][c];
            int u = nodes[v].head;
            if (u < 0) return rows[-u][c];
            while (u && ord(s[nodes[u].first_pos]) != c) u = nodes[u].sibling;
            return u;
        } else {
            return nodes[v].next[c];
        }
    }

    void connect(int v, int c, int u) {
        if constexpr (parent_only) nodes[u].parent = v;
        if constexpr (sparse) {
            if (u < row_limit) rows.emplace_back();
            if (v < row_limit) rows[v][c] = u;
            else {
                int &head = nodes[v].head;
                if (head < 0) rows[-head][c] = u;
                else if (head && rows.size() < 2 * row_limit) {
                    rows.emplace_back();
                    rows.back()[ord(s[nodes[head].first_pos])] = head;
                    rows.back()[c] = u;
                    head = 1 - (int)rows.size();
                } else {
                    nodes[u].sibling = head;
                    head = u;
                }
            }
        } else {
            nodes[v].next[c] = u;
        }
    }

protected:
    void reserve_tree(size_t n) {
        assert(n <= size_t(INT_MAX - 2));
        if constexpr (sparse) rows.reserve(min(size_t(2 * row_limit), n + 2));
        nodes.reserve(n + 2);
        s.reserve(n);
    }

    int append(char ch, const Series *series) {
        assert(s.size() < size_t(INT_MAX - 2));
        int c = ord(ch);
        int pos = s.size();
        if constexpr (sparse) {
            if (!pos) {
                rows.emplace_back();
                rows.emplace_back();
            }
        }
        int p = suffix_link(last, pos, ch, series);
        last = transition(p, c);
        if (last < 2) {
            int len = nodes[p].len + 2;
            int link = len == 1 ? 1 : transition(suffix_link(nodes[p].link, pos, ch, series), c);
            last = nodes.size();
            nodes.emplace_back(link, len, pos);
            connect(p, c, last);
        }
        s.push_back(ch);
        return last;
    }

    Series make_series(int v, const Series *series) const {
        int u = nodes[v].link;
        int diff = nodes[v].len - nodes[u].len;
        if (u > 1 && diff == nodes[u].len - nodes[nodes[u].link].len)
            return {series[u].link, series[u].shortest, 0};
        return {u, nodes[v].len, 0};
    }

    pair<int, int> partition_step(int v, int i, Series *series, const int *count) const {
        pair<int, int> best{i, -1};
        for (; v > 1; v = series[v].link) {
            auto &g = series[v];
            int from = i - g.shortest;
            int u = nodes[v].link;
            if (u != g.link) {
                int p = series[u].prev;
                if (count[p] <= count[from]) from = p;
            }
            g.prev = from;
            if (count[from] < best.first) best = {count[from], from};
        }
        return best;
    }
};
}

template<int W, int start = 'a', bool parent_only = false>
struct PalindromicTree: palindromic_tree_detail::Tree<W, start, parent_only, false> {
    using Tree = palindromic_tree_detail::Tree<W, start, parent_only, false>;
    using Partitions = palindromic_tree_detail::Partitions;
    using Tree::nodes;
    using Tree::s;
    vector<int> path;

    PalindromicTree() = default;

    explicit PalindromicTree(const string &t) {
        reserve(t.size());
        build(t);
    }

    void reserve(size_t n) {
        this->reserve_tree(n);
        path.reserve(n);
    }

    int add(char ch) {
        int v = this->append(ch, nullptr);
        ++nodes[v].occ;
        path.push_back(v);
        return v;
    }

    void build(const string &t) {
        size_t n = t.size();
        assert(n <= size_t(INT_MAX - 2) - s.size());
        for (size_t i = 0; i < n; ++i) add(t[i]);
    }

    vector<int> count() const {
        vector<int> res(nodes.size());
        for (int i = 0; i < (int)nodes.size(); ++i) res[i] = nodes[i].occ;
        for (int v = (int)nodes.size() - 1; v >= 2; --v) {
            res[nodes[v].link] += res[v];
        }
        return res;
    }

    Partitions min_partitions() const {
        int n = s.size(), size = nodes.size();
        vector<typename Tree::Series> series(size);
        for (int v = 2; v < size; ++v) series[v] = this->make_series(v, series.data());
        Partitions result{vector<int>(n + 1), vector<int>(n + 1, -1)};
        for (int i = 1; i <= n; ++i) {
            auto p = this->partition_step(path[i - 1], i, series.data(), result.count.data());
            result.count[i] = p.first + 1;
            result.prev[i] = p.second;
        }
        return result;
    }
};

template<int W, int start = 'a'>
class PalindromicPartition: private palindromic_tree_detail::Tree<W, start, false, true> {
    using Tree = palindromic_tree_detail::Tree<W, start, false, true>;
    using Partitions = palindromic_tree_detail::Partitions;
    using Series = typename Tree::Series;
    Partitions result{{0}, {-1}};
    vector<Series> series = vector<Series>(2);

public:
    PalindromicPartition() = default;

    explicit PalindromicPartition(const string &s) {
        reserve(s.size());
        build(s);
    }

    void reserve(size_t n) {
        this->reserve_tree(n);
        result.count.reserve(n + 1);
        result.prev.reserve(n + 1);
        series.reserve(n + 2);
    }

    int add(char c) {
        int v = this->append(c, series.data());
        if (v == (int)series.size()) series.push_back(this->make_series(v, series.data()));
        auto p = this->partition_step(v, result.count.size(), series.data(), result.count.data());
        result.count.push_back(p.first + 1);
        result.prev.push_back(p.second);
        return count();
    }

    void build(const string &s) {
        for (char c : s) add(c);
    }

    int count() const {
        return result.count.back();
    }

    const Partitions &partitions() const {
        return result;
    }
};

#endif

/**
 * @brief 回文木(Palindromic Tree)
 */
