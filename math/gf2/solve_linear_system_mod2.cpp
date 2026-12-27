#ifndef FIRIEXP_LIBRARY_MATH_GF2_SOLVE_LINEAR_SYSTEM_MOD2_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_SOLVE_LINEAR_SYSTEM_MOD2_CPP

#include "matrix_mod2.cpp"

struct LinearSystemSolutionMod2 {
    int rank;
    DynamicBitset particular;
    vector<DynamicBitset> basis;
};

inline optional<LinearSystemSolutionMod2> solve_linear_system_mod2(
    vector<DynamicBitset> a, DynamicBitset b, int variables = -1, bool build_basis = true) {
    int n = (int)a.size();
    assert(variables >= -1 && b.size() == n);
    int m = variables < 0 ? (n ? a[0].size() : 0) : variables;
    for ([[maybe_unused]] const auto& row : a) assert(row.size() == m);
    vector<int> pivot, where(m, -1);
    int rank = 0;
    constexpr int block = matrix_mod2_detail::block_size;
    if (n >= (1 << block) && m >= block) {
        using matrix_mod2_detail::BitsetAccess;
        for (int i = 0; i < n; ++i) {
            DynamicBitset row(m + 1);
            const auto& src = BitsetAccess::words(a[i]);
            copy(src.begin(), src.end(), BitsetAccess::words(row).begin());
            row.assign(m, b.test(i));
            a[i] = std::move(row);
        }
        rank = matrix_mod2_detail::rank_tables<true>(a, m + 1);
        for (int i = 0; i < rank; ++i) {
            int col = a[i].find_first();
            if (col == m) return nullopt;
            pivot.push_back(col);
            where[col] = i;
            b.assign(i, a[i].test(m));
        }
    } else {
        for (int col = 0; col < m && rank < n; ++col) {
            int row = rank;
            while (row < n && !a[row].test(col)) ++row;
            if (row == n) continue;
            swap(a[row], a[rank]);
            bool value = b.test(row);
            b.assign(row, b.test(rank));
            b.assign(rank, value);
            for (int i = 0; i < n; ++i) {
                if (i == rank || !a[i].test(col)) continue;
                a[i].xor_from_word(a[rank], col / 64);
                if (value) b.flip(i);
            }
            where[col] = rank++;
            pivot.push_back(col);
        }
        for (int i = rank; i < n; ++i) if (b.test(i)) return nullopt;
    }

    LinearSystemSolutionMod2 result{rank, DynamicBitset(m), {}};
    for (int i = 0; i < rank; ++i) result.particular.assign(pivot[i], b.test(i));
    if (!build_basis) return result;
    result.basis.reserve(m - rank);
    for (int col = 0; col < m; ++col) {
        if (where[col] != -1) continue;
        DynamicBitset v(m);
        v.set(col);
        for (int i = 0; i < rank; ++i) v.assign(pivot[i], a[i].test(col));
        result.basis.push_back(std::move(v));
    }
    return result;
}

#endif

/**
 * @brief mod 2の連立一次方程式(基底・特殊解)
 */
