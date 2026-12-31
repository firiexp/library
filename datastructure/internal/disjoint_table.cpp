#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_DISJOINT_TABLE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_DISJOINT_TABLE_CPP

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

template<class T, class Merge>
inline void build_rows(vector<vector<T>> &table, int base, int lg, Merge merge) {
    const auto &v = table[base];
    for (int k = 1; k < lg; ++k) {
        size_t len = size_t(1) << k;
        auto &row = table[base + k];
        row.resize(v.size());
        for (size_t mid = len; mid < v.size(); mid += 2 * len) {
            size_t end = min(v.size(), mid + len);
            row[mid - 1] = v[mid - 1];
            row[mid] = v[mid];
            for (size_t j = mid - 1; j > mid - len; --j) row[j - 1] = merge(v[j - 1], row[j]);
            for (size_t j = mid + 1; j < end; ++j) row[j] = merge(row[j - 1], v[j]);
        }
    }
}
}

#endif

/**
 * @brief Disjoint Sparse Table の行の構築
 */
