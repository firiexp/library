#ifndef FIRIEXP_LIBRARY_MATH_GF2_MATRIX_MOD2_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_MATRIX_MOD2_CPP

#include "../../datastructure/bitset/dynamic_bitset.cpp"

namespace matrix_mod2_detail {
struct BitsetAccess {
    static const auto &words(const DynamicBitset &row) { return row.a; }
    static auto &words(DynamicBitset &row) { return row.a; }
};

constexpr int block_size = 8;

inline bool use_tables(const vector<DynamicBitset> &a, int columns, int min_rows = 512) {
    int n = (int)a.size();
    if (n < min_rows || columns < 128 || a[0].size() < 128) return false;
    long long sample = 0;
    for (int i = 0; i < 8; ++i) sample += a[(long long)n * i / 8].count();
    return sample >= 2LL * a[0].size();
}

inline int block_bits(const DynamicBitset &row, int col) {
    return (BitsetAccess::words(row)[col / 64] >> (col % 64)) & ((1 << block_size) - 1);
}

inline void product_tables(const vector<DynamicBitset> &a, const vector<DynamicBitset> &b,
                           vector<DynamicBitset> &product) {
    constexpr int tile_words = 16;
    using Word = unsigned long long;
    vector<array<Word, tile_words>> table(1 << block_size);
    vector<int> keys(a.size());
    int words = (int)BitsetAccess::words(product[0]).size();
    for (int col = 0; col < (int)b.size(); col += block_size) {
        int subsets = 1 << min(block_size, (int)b.size() - col);
        for (size_t i = 0; i < a.size(); ++i) keys[i] = block_bits(a[i], col);
        for (int start = 0; start < words; start += tile_words) {
            int length = min(tile_words, words - start);
            for (int mask = 1; mask < subsets; ++mask) {
                int bit = __builtin_ctz((unsigned)mask);
                const auto &row = BitsetAccess::words(b[col + bit]);
                const auto &previous = table[mask & (mask - 1)];
                for (int j = 0; j < length; ++j) table[mask][j] = previous[j] ^ row[start + j];
            }
            for (size_t i = 0; i < a.size(); ++i) {
                const auto &entry = table[keys[i]];
                auto &row = BitsetAccess::words(product[i]);
                for (int j = 0; j < length; ++j) row[start + j] ^= entry[j];
            }
        }
    }
}

inline int rank_scalar(vector<DynamicBitset> &a, int m, int start, int rank) {
    int n = (int)a.size();
    for (int col = start; col < m && rank < n; ++col) {
        int pivot = rank;
        while (pivot < n && !a[pivot].test(col)) ++pivot;
        if (pivot == n) continue;
        swap(a[pivot], a[rank]);
        for (int i = rank + 1; i < n; ++i) {
            if (a[i].test(col)) a[i].xor_from_word(a[rank], col / 64);
        }
        ++rank;
    }
    return rank;
}

template<bool reduced = false, bool require_full_rank = false>
inline int rank_tables(vector<DynamicBitset> &a, int m) {
    int n = (int)a.size();
    int rank = 0;
    vector<DynamicBitset> table(1 << block_size, DynamicBitset(m));
    for (int start = 0; start < m && rank < n; start += block_size) {
        int word = start / 64;
        int first = rank, pivots = 0;
        for (int bit = 0; bit < min(block_size, m - start) && rank < n; ++bit) {
            int mask = 1 << bit;
            int pivot = rank;
            while (pivot < n) {
                int key = block_bits(a[pivot], start);
                if ((key ^ block_bits(table[key & pivots], start)) & mask) break;
                ++pivot;
            }
            if (pivot == n) {
                if constexpr (require_full_rank) return rank;
                continue;
            }
            swap(a[pivot], a[rank]);
            a[rank].xor_from_word(table[block_bits(a[rank], start) & pivots], word);
            for (int subset = pivots; ; subset = (subset - 1) & pivots) {
                auto &entry = table[subset | mask];
                entry = table[subset];
                entry.xor_from_word(a[rank], word);
                if (block_bits(table[subset], start) & mask) swap(entry, table[subset]);
                if (subset == 0) break;
            }
            pivots |= mask;
            ++rank;
        }
        if (!pivots) {
            if constexpr (!reduced) return rank_scalar(a, m, start + block_size, rank);
            int next = m;
            for (int i = rank; i < n; ++i) {
                int col = a[i].find_first();
                if (col != -1) next = min(next, col);
                if (next <= start + block_size) break;
            }
            if (next == m) break;
            start = next / block_size * block_size - block_size;
            continue;
        }
        for (int i = reduced ? 0 : rank; i < n; ++i) {
            if (reduced && first <= i && i < rank) continue;
            int key = block_bits(a[i], start) & pivots;
            if (key) a[i].xor_from_word(table[key], word);
        }
        if constexpr (reduced) {
            for (int mask = pivots; mask; mask &= mask - 1) swap(a[first++], table[mask & -mask]);
        }
    }
    return rank;
}
}

inline vector<DynamicBitset> matrix_product_mod2(const vector<DynamicBitset> &a,
                                          const vector<DynamicBitset> &b, int columns = -1) {
    assert(columns >= -1);
    int k = columns < 0 ? (b.empty() ? 0 : b[0].size()) : columns;
    for ([[maybe_unused]] const auto &row : b) assert(row.size() == k);
    vector<DynamicBitset> product;
    product.reserve(a.size());
    if (matrix_mod2_detail::use_tables(a, k)) {
        for ([[maybe_unused]] const auto &row : a) assert((size_t)row.size() == b.size());
        product.resize(a.size(), DynamicBitset(k));
        matrix_mod2_detail::product_tables(a, b, product);
        return product;
    }
    for (const auto &row : a) {
        assert((size_t)row.size() == b.size());
        auto &result = product.emplace_back(k);
        if (k == 0) continue;
        for (int j = row.find_first(); j != -1; j = row.find_next(j)) result ^= b[j];
    }
    return product;
}

inline int matrix_rank_mod2(vector<DynamicBitset> a) {
    int m = a.empty() ? 0 : a[0].size();
    for ([[maybe_unused]] const auto &row : a) assert(row.size() == m);
    if (matrix_mod2_detail::use_tables(a, m)) return matrix_mod2_detail::rank_tables(a, m);
    return matrix_mod2_detail::rank_scalar(a, m, 0, 0);
}

inline int matrix_determinant_mod2(vector<DynamicBitset> a) {
    int n = (int)a.size();
    assert(a.empty() || a[0].size() == n);
    return matrix_rank_mod2(std::move(a)) == n;
}

#endif

/**
 * @brief mod 2の行列演算(積・階数・行列式)
 */
