#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_CPP

template<int W, int start = 'a', bool parent_only = false>
struct PalindromicTree {
    static_assert(0 < W && W <= 256 && 0 <= start && start <= 256 - W);
    static constexpr bool sparse = parent_only && W > 8;
    static constexpr int row_limit = (1UL << 18) / W;

    struct Children {
        int next[W];
        Children() { fill(next, next + W, -1); }
    };

    struct WithParent: Children {
        int parent = -1;
    };

    struct SparseEdges {
        int parent = -1, head = 0, sibling = 0;
    };

    using Edges = conditional_t<sparse, SparseEdges, conditional_t<parent_only, WithParent, Children>>;

    struct Node: Edges {
        int link, len, first_pos, occ = 0;

        Node(int link, int len, int first_pos)
            : link(link), len(len), first_pos(first_pos) {}
    };

    vector<Node> nodes;
    vector<int> path;
    string s;
    int last;

private:
    struct NoRows {};
    conditional_t<sparse, vector<array<int, W>>, NoRows> rows;

    int suffix_link(int v, int pos, char ch) const {
        while (v > 1) {
            int j = pos - 1 - nodes[v].len;
            if (j >= 0 && s[j] == ch) return v;
            v = nodes[v].link;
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

public:
    struct Partitions {
        vector<int> count, prev;
    };

    PalindromicTree() : last(1) {
        nodes.reserve(2);
        nodes.emplace_back(0, -1, -1);
        nodes.emplace_back(0, 0, -1);
    }

    explicit PalindromicTree(const string &t) : PalindromicTree() {
        reserve(t.size());
        build(t);
    }

    void reserve(size_t n) {
        assert(n <= size_t(INT_MAX - 2));
        if constexpr (sparse) rows.reserve(min(size_t(2 * row_limit), n + 2));
        nodes.reserve(n + 2);
        path.reserve(n);
        s.reserve(n);
    }

    static int ord(unsigned char c) {
        int k = int(c) - start;
        assert(0 <= k && k < W);
        return k;
    }

    int add(char ch) {
        assert(s.size() < size_t(INT_MAX - 2));
        int c = ord(ch);
        int pos = s.size();
        if constexpr (sparse) {
            if (!pos) {
                rows.emplace_back();
                rows.emplace_back();
            }
        }
        int p = suffix_link(last, pos, ch);
        last = transition(p, c);
        if (last < 2) {
            int len = nodes[p].len + 2;
            int link = len == 1 ? 1 : transition(suffix_link(nodes[p].link, pos, ch), c);
            last = nodes.size();
            nodes.emplace_back(link, len, pos);
            connect(p, c, last);
        }
        s.push_back(ch);
        ++nodes[last].occ;
        path.push_back(last);
        return last;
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
        vector<int> diff(size), series(size);
        for (int v = 2; v < size; ++v) {
            int link = nodes[v].link;
            diff[v] = nodes[v].len - nodes[link].len;
            series[v] = diff[v] == diff[link] ? series[link] : link;
        }
        Partitions result{vector<int>(n + 1, n + 1), vector<int>(n + 1, -1)};
        result.count[0] = 0;
        vector<pair<int, int>> best(size, {n + 1, -1});
        for (int i = 1; i <= n; ++i) {
            for (int v = path[i - 1]; nodes[v].len > 0; v = series[v]) {
                int from = i - nodes[series[v]].len - diff[v];
                best[v] = {result.count[from], from};
                int link = nodes[v].link;
                if (diff[v] == diff[link]) best[v] = min(best[v], best[link]);
                if (best[v].first + 1 < result.count[i]) {
                    result.count[i] = best[v].first + 1;
                    result.prev[i] = best[v].second;
                }
            }
        }
        return result;
    }
};

template<int W, int start = 'a'>
class PalindromicPartition {
    using Partitions = typename PalindromicTree<W, start>::Partitions;
    PalindromicTree<W, start> tree;
    Partitions result{{0}, {-1}};
    vector<int> diff{0, 0}, series{0, 0};
    vector<pair<int, int>> best = vector<pair<int, int>>(2, {INT_MAX, -1});

public:
    PalindromicPartition() = default;

    explicit PalindromicPartition(const string &s) {
        reserve(s.size());
        build(s);
    }

    void reserve(size_t n) {
        tree.reserve(n);
        result.count.reserve(n + 1);
        result.prev.reserve(n + 1);
        diff.reserve(n + 2);
        series.reserve(n + 2);
        best.reserve(n + 2);
    }

    int add(char c) {
        int last = tree.add(c);
        const auto &nodes = tree.nodes;
        if (diff.size() < nodes.size()) {
            int v = diff.size(), link = nodes[v].link;
            diff.push_back(nodes[v].len - nodes[link].len);
            series.push_back(diff[v] == diff[link] ? series[link] : link);
            best.emplace_back(INT_MAX, -1);
        }
        int i = result.count.size();
        result.count.push_back(i + 1);
        result.prev.push_back(-1);
        for (int v = last; nodes[v].len > 0; v = series[v]) {
            int from = i - nodes[series[v]].len - diff[v];
            best[v] = {result.count[from], from};
            int link = nodes[v].link;
            if (diff[v] == diff[link]) best[v] = min(best[v], best[link]);
            if (best[v].first + 1 < result.count[i]) {
                result.count[i] = best[v].first + 1;
                result.prev[i] = best[v].second;
            }
        }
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
