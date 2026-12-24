#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_LONGEST_PALINDROME_QUERY_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_LONGEST_PALINDROME_QUERY_CPP

#include "../../datastructure/static_range/sparsetable.cpp"

class LongestPalindromeQuery {
    struct Maximum {
        using T = int;
        static int f(int a, int b) { return max(a, b); }
    };
    SparseTable<Maximum> table;
    int block_log = 0;
    int n;
    size_t base = 1;
    vector<int> tree;

    template<int Direction>
    int search_side(size_t node, int bound, int best) const {
        long long width = 1;
        while (best < bound) {
            int up = __builtin_ctzll(node + (Direction < 0));
            node >>= up;
            width <<= up;
            if (tree[node] > best && tree[node] > bound - width) {
                while (width > 1) {
                    width /= 2;
                    node = 2 * node + (Direction < 0);
                    if (tree[node] > bound - width) continue;
                    best = max(best, tree[node]);
                    bound -= width;
                    node += Direction;
                    if (best >= bound) return best;
                }
                return max(best, min(tree[node], bound));
            }
            best = max(best, tree[node]);
            if (best >= bound - width) break;
            bound -= width;
            node += Direction;
        }
        return best;
    }

public:
    explicit LongestPalindromeQuery(const string &s) : n(s.size()) {
        assert(s.size() <= size_t(numeric_limits<int>::max()));
        while (base < 2 * s.size()) base *= 2;
        tree.resize(2 * base);
        size_t left = 0, right = 0;
        for (size_t i = 1; i < 2 * s.size(); ++i) {
            size_t d = i & 1;
            if (i < right) d = min(size_t(tree[base + left + (right - i)]), right - i);
            while (d < i && i + d < 2 * s.size() && s[(i - d) / 2 - 1] == s[(i + d) / 2]) d += 2;
            tree[base + i] = d;
            if (i + d > right) left = i - d, right = i + d;
        }
        for (size_t i = base - 1; i; --i) tree[i] = max(tree[2 * i], tree[2 * i + 1]);
        while ((1 << block_log) < __builtin_ctzll(base)) ++block_log;
        block_log = min(block_log + 2, __builtin_ctzll(base));
        size_t blocks = base >> block_log;
        table.build(vector<int>(tree.begin() + blocks, tree.begin() + 2 * blocks));
    }

    int query(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return 0;
        size_t m = base + l + r;
        int best = tree[m];
        if (best >= r - l) return r - l;
        int block = 1 << block_log;
        if (r - l >= block) {
            size_t a = 2U * l, b = 2U * r;
            int high = min(r - l, table.query(a >> block_log, ((b - 1) >> block_log) + 1));
            int x = (a + high + block - 1) >> block_log, y = (b - high + 1) >> block_log;
            if (x < y) best = max(best, table.query(x, y));
            if (best == high) return best;
        }
        best = search_side<-1>(m - 1, r - l - 1, best);
        return search_side<1>(m + 1, r - l - 1, best);
    }
};

#endif

/**
 * @brief 区間内の最長回文の長さ
 */
