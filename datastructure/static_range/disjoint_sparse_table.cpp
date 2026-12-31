#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_DISJOINT_SPARSE_TABLE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_DISJOINT_SPARSE_TABLE_CPP

#include "../internal/disjoint_table.cpp"

template<class F>
struct DisjointSparseTable {
    using T = typename F::T;

private:
    vector<vector<T>> table;
    int shift = 0;

    static int height(int n) {
        return n > 1 ? static_range_detail::top_bit(n - 1) + 1 : n;
    }

    T get(int base, int l, int r) const {
        if (l == r) return table[base][l];
        const auto &row = table[base + static_range_detail::top_bit(l ^ r)];
        return F::f(row[l], row[r]);
    }

public:
    DisjointSparseTable() = default;
    explicit DisjointSparseTable(const vector<T> &v) { build(v); }

    void build(const vector<T> &v) {
        int n = v.size(), lg = height(n);
        assert(n >= 0 && size_t(n) == v.size());
        shift = n <= 128 ? lg : static_range_detail::top_bit(lg);
        int blocks = shift == lg ? 0 : n >> shift;
        int levels = height(blocks);
        table.resize(shift + levels + (blocks ? 2 : 0));
        if (!n) return;
        table[0] = v;
        auto merge = [](const T &x, const T &y) { return F::f(x, y); };
        static_range_detail::build_rows(table, 0, shift, merge);
        if (!blocks) return;
        int width = 1 << shift;
        auto &prefix = table[shift], &suffix = table[shift + 1], &whole = table[shift + 2];
        prefix.resize(n);
        suffix.resize(n);
        whole.resize(blocks);
        for (int l = 0, r; l < n; l = r) {
            r = l + min(width, n - l);
            prefix[l] = v[l];
            suffix[r - 1] = v[r - 1];
            for (int j = l + 1; j < r; ++j) prefix[j] = F::f(prefix[j - 1], v[j]);
            for (int j = r - 1; j > l; --j) suffix[j - 1] = F::f(v[j - 1], suffix[j]);
            if (r - l == width) whole[l >> shift] = prefix[r - 1];
        }
        static_range_detail::build_rows(table, shift + 2, levels, merge);
    }

    T query(int l, int r) const {
        if (l >= r) return F::e();
        assert(l >= 0 && !table.empty() && size_t(r) <= table[0].size());
        --r;
        if (!((l ^ r) >> shift)) return get(0, l, r);
        int a = l >> shift, b = r >> shift;
        const auto &prefix = table[shift], &suffix = table[shift + 1];
        if (a + 1 == b) return F::f(suffix[l], prefix[r]);
        return F::f(F::f(suffix[l], get(shift + 2, a + 1, b - 1)), prefix[r]);
    }
};

#endif

/**
 * @brief Disjoint Sparse Table
 */
