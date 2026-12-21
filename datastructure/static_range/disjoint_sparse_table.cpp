#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_DISJOINT_SPARSE_TABLE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_DISJOINT_SPARSE_TABLE_CPP

namespace static_range_detail {
inline int top_bit(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_clz(1u) - __builtin_clz(x);
#else
    int b = 0;
    while (x >>= 1) ++b;
    return b;
#endif
}
}

template<class F>
struct DisjointSparseTable {
    using T = typename F::T;

private:
    vector<vector<T>> table;

public:
    DisjointSparseTable() = default;
    explicit DisjointSparseTable(const vector<T> &v) { build(v); }

    void build(const vector<T> &v) {
        int n = v.size();
        int lg = n > 1 ? static_range_detail::top_bit(n - 1) + 1 : n;
        table.resize(lg);
        if (n == 0) return;
        table[0] = v;
        for (int k = 1; k < lg; ++k) {
            size_t len = size_t(1) << k;
            auto &row = table[k];
            size_t tail = v.size() & (2 * len - 1);
            row.resize(tail <= len ? v.size() - tail : v.size());
            for (size_t mid = len; mid < v.size(); mid += 2 * len) {
                row[mid - 1] = v[mid - 1];
                row[mid] = v[mid];
                size_t width = min(len, v.size() - mid);
                size_t j = 1;
                for (; j < width; ++j) {
                    row[mid - 1 - j] = F::f(v[mid - 1 - j], row[mid - j]);
                    row[mid + j] = F::f(row[mid + j - 1], v[mid + j]);
                }
                for (; j < len; ++j)
                    row[mid - 1 - j] = F::f(v[mid - 1 - j], row[mid - j]);
            }
        }
    }

    T query(int l, int r) const {
        if (l >= r) return F::e();
        --r;
        if (l == r) return table[0][l];
        int k = static_range_detail::top_bit(l ^ r);
        return F::f(table[k][l], table[k][r]);
    }
};

#endif

/**
 * @brief Disjoint Sparse Table
 */
