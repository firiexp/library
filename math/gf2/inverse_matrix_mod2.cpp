#ifndef FIRIEXP_LIBRARY_MATH_GF2_INVERSE_MATRIX_MOD2_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_INVERSE_MATRIX_MOD2_CPP

#include "matrix_mod2.cpp"

inline vector<DynamicBitset> inverse_matrix_mod2(vector<DynamicBitset> a) {
    int n = (int)a.size();
    for ([[maybe_unused]] const auto &row : a) assert(row.size() == n);
    if (!n) return {};
    using matrix_mod2_detail::BitsetAccess;
    int words = (int)BitsetAccess::words(a[0]).size();
    if (n <= (numeric_limits<int>::max() - 63) / 2 &&
        (n >= 1024 || matrix_mod2_detail::use_tables(a, n, 256))) {
        int offset = 64 * words;
        DynamicBitset columns(n);
        for (const auto &row : a) {
            if (row.none()) return {};
            columns |= row;
        }
        if (!columns.all()) return {};
        for (int i = 0; i < n; ++i) {
            DynamicBitset row(offset + n);
            const auto &src = BitsetAccess::words(a[i]);
            copy(src.begin(), src.end(), BitsetAccess::words(row).begin());
            row.set(offset + i);
            a[i] = std::move(row);
        }
        if (matrix_mod2_detail::rank_tables<true, true>(a, offset + n) != n) return {};
        for (auto &row : a) {
            DynamicBitset result(n);
            const auto &src = BitsetAccess::words(row);
            copy_n(src.begin() + words, words, BitsetAccess::words(result).begin());
            row = std::move(result);
        }
        return a;
    }

    int stride = 2 * words;
    vector<unsigned long long> rows(size_t(n) * stride);
    for (int i = 0; i < n; ++i) {
        auto *row = rows.data() + size_t(i) * stride;
        const auto &src = BitsetAccess::words(a[i]);
        copy(src.begin(), src.end(), row);
        row[words + i / 64] = 1ULL << (i % 64);
    }
    auto *end = rows.data() + rows.size();
    auto *pivot = rows.data();
    for (int col = 0; col < n; ++col, pivot += stride) {
        int word = col / 64;
        auto bit = 1ULL << (col % 64);
        auto *p = pivot;
        while (p != end && !(p[word] & bit)) p += stride;
        if (p == end) return {};
        if (p != pivot) swap_ranges(p + word, p + stride, pivot + word);
        for (auto *row = rows.data(); row != end; row += stride) {
            if (row == pivot || !(row[word] & bit)) continue;
            for (int j = word; j < stride; ++j) row[j] ^= pivot[j];
        }
    }
    for (int i = 0; i < n; ++i) {
        auto *row = rows.data() + size_t(i) * stride;
        copy_n(row + words, words, BitsetAccess::words(a[i]).begin());
    }
    return a;
}

#endif

/**
 * @brief mod 2の逆行列
 */
