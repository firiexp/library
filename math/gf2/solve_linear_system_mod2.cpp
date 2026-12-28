#ifndef FIRIEXP_LIBRARY_MATH_GF2_SOLVE_LINEAR_SYSTEM_MOD2_CPP
#define FIRIEXP_LIBRARY_MATH_GF2_SOLVE_LINEAR_SYSTEM_MOD2_CPP

#include "../../datastructure/bitset/dynamic_bitset.cpp"

struct LinearSystemSolutionMod2 {
    int rank;
    DynamicBitset particular;
    vector<DynamicBitset> basis;
};

inline optional<LinearSystemSolutionMod2> solve_linear_system_mod2(
    vector<DynamicBitset> a, DynamicBitset b, int variables = -1, bool build_basis = true) {
    int n = int(a.size());
    assert(variables >= -1 && b.size() == n);
    int m = variables < 0 ? (n ? a[0].size() : 0) : variables;
    vector<unsigned char> rhs(n);
    for (int i = 0; i < n; ++i) {
        assert(a[i].size() == m);
        rhs[i] = b.test(i);
    }
    struct Entry {
        DynamicBitset row;
        int key = 0, value = 0;
    };
    int width = n < 64 ? 2 : n < 1024 ? 4 : 8;
    int size = 1 << width;
    vector<Entry> table(size);
    vector<int> pivot;
    pivot.reserve(min(n, m));
    int rank = 0;
    auto eliminate = [&](int start, int mask, int i, int first_word) {
        int k = int((a[i].word(start / 64) >> (start & 63)) & (size - 1));
        if (k & mask) {
            auto &e = table[k & mask];
            a[i].xor_from_word(e.row, first_word);
            rhs[i] ^= e.value;
            k ^= e.key;
        }
        return k;
    };
    auto add = [&](int first_word, int &mask, int i, int k) {
        int bit = k & -k;
        for (int s = mask; s; s = (s - 1) & mask) {
            auto &prev = table[s], &e = table[s | bit];
            e.row = a[i];
            e.row.xor_from_word(prev.row, first_word);
            e.key = k ^ prev.key;
            e.value = rhs[i] ^ prev.value;
            if (prev.key & bit) swap(e, prev);
        }
        auto &e = table[bit];
        swap(e.row, a[i]);
        e.key = k;
        e.value = rhs[i];
        mask |= bit;
    };
    int blocks = m / width + (m % width != 0);
    for (int block = 0; block < blocks && rank < n; ++block) {
        int start = width * block, mask = 0, first = rank;
        int i = rank;
        for (; i < n && mask != size - 1; ++i) {
            int k = eliminate(start, mask, i, start / 64);
            if (!k) continue;
            add(start / 64, mask, i, k);
            if (i != rank) {
                swap(a[i], a[rank]);
                rhs[i] = rhs[rank];
            }
            ++rank;
        }
        for (; i < n; ++i) eliminate(start, size - 1, i, start / 64);
        if (!mask) {
            int next = m;
            for (int j = rank; j < n; ++j) {
                int col = a[j].find_next(start);
                if (col >= 0) next = min(next, col);
                if (next - start == width) break;
            }
            if (next == m) break;
            block = next / width - 1;
            continue;
        }
        for (int j = 0; j < width; ++j) {
            int bit = 1 << j;
            if (!(mask & bit)) continue;
            auto &e = table[bit];
            swap(a[first], e.row);
            rhs[first++] = e.value;
            pivot.push_back(start + j);
        }
    }
    for (int i = rank; i < n; ++i) if (rhs[i]) return nullopt;
    LinearSystemSolutionMod2 result{rank, DynamicBitset(m), {}};
    vector<int> pos;
    DynamicBitset free_columns;
    if (build_basis && rank != m) {
        result.basis.reserve(m - rank);
        pos.resize(m);
        free_columns = DynamicBitset(m);
        for (int j = 0, i = 0; j < m; ++j) {
            if (i < rank && pivot[i] == j) ++i;
            else {
                pos[j] = j - i;
                free_columns.set(j);
                result.basis.emplace_back(m).set(j);
            }
        }
    }
    if (result.basis.size() <= 32) {
        for (int i = rank - 1; i >= 0; --i) {
            if ((rhs[i] ^ a[i].count_and(result.particular)) & 1) result.particular.set(pivot[i]);
            for (auto &v : result.basis)
                if (a[i].count_and(v) & 1) v.set(pivot[i]);
        }
        return result;
    }
    int skip = free_columns.find_first() / 64;
    for (int i = rank; i > 0; ) {
        int top = i, start = pivot[i - 1] / width * width, mask = 0;
        int first_word = max(skip, start / 64);
        while (i && pivot[i - 1] >= start) {
            --i;
            add(first_word, mask, i, 1 << (pivot[i] - start));
        }
        for (int j = 0; j < i; ++j) eliminate(start, mask, j, first_word);
        for (int j = i; j < top; ++j) {
            auto &e = table[1 << (pivot[j] - start)];
            if (e.value) result.particular.set(pivot[j]);
            swap(a[j], e.row);
        }
    }
    for (int w = skip; w < (m + 63LL) / 64; ++w) {
        auto mask = free_columns.word(w);
        if (!mask) continue;
        for (int i = 0; i < rank && pivot[i] / 64 <= w; ++i) {
            auto x = a[i].word(w) & mask;
            for (; x; x &= x - 1) {
#if defined(__GNUC__) || defined(__clang__)
                int k = __builtin_ctzll(x);
#else
                int k = bitset_count_detail::ones((x & -x) - 1);
#endif
                result.basis[pos[w * 64 + k]].set(pivot[i]);
            }
        }
    }
    return result;
}

#endif

/**
 * @brief mod 2の連立一次方程式(基底・特殊解)
 */
