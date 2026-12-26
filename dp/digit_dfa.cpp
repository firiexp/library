#ifndef FIRIEXP_LIBRARY_DP_DIGIT_DFA_CPP
#define FIRIEXP_LIBRARY_DP_DIGIT_DFA_CPP

#include "../string/internal/dfa_table.cpp"

namespace digit_dfa_detail {
    inline int consecutive(array<int, 10>& row, int x, int m) {
        if (m - x >= 10) {
            iota(row.begin(), row.end(), x);
            return x + 10 == m ? 0 : x + 10;
        }
        for (int& to : row) {
            to = x;
            if (++x == m) x = 0;
        }
        return x;
    }
}

inline DFA<10> digit_value_mod(int m, int r = 0) {
    assert(m > 0 && 0 <= r && r < m);
    DFA<10> a{{}, vector<char>(m), 0};
    a.next.reserve(m);
    a.accept[r] = true;
    int x = 0;
    for (int v = 0; v < m; ++v) x = digit_dfa_detail::consecutive(a.next.emplace_back(), x, m);
    return a;
}

inline DFA<10> digit_sum_mod(int m, int r = 0) {
    assert(m > 0 && 0 <= r && r < m);
    DFA<10> a{{}, vector<char>(m), 0};
    a.next.reserve(m);
    a.accept[r] = true;
    for (int v = 0; v < m; ++v) digit_dfa_detail::consecutive(a.next.emplace_back(), v, m);
    return a;
}

inline DFA<10> digit_sum_exact(int k) {
    assert(0 <= k && k < numeric_limits<int>::max());
    DFA<10> a{{}, vector<char>(k + 1), 0};
    a.next.reserve(k + 1);
    a.accept[k] = true;
    for (int v = 0; v <= k; ++v) {
        auto& row = a.next.emplace_back();
        int len = min(10, k - v + 1);
        iota(row.begin(), row.begin() + len, v);
        fill(row.begin() + len, row.end(), -1);
    }
    return a;
}

inline DFA<10> no_equal_adjacent() {
    DFA<10> a{vector<array<int, 10>>(11), vector<char>(11, true), 10};
    for (int v = 0; v <= 10; ++v) {
        for (int d = 0; d < 10; ++d) a.next[v][d] = v == d ? -1 : d;
    }
    return a;
}

inline DFA<10> required_digits(int mask) {
    assert(0 <= mask && mask < (1 << 10));
    array<int, 10> bit{};
    int n = 1;
    for (int d = 0; d < 10; ++d) {
        if (mask >> d & 1) bit[d] = n, n *= 2;
    }
    DFA<10> a{vector<array<int, 10>>(n), vector<char>(n), 0};
    a.accept[n - 1] = true;
    for (int v = 0; v < n; ++v) {
        for (int d = 0; d < 10; ++d) a.next[v][d] = v | bit[d];
    }
    return a;
}

#endif

/**
 * @brief 数字列の条件を表す有限オートマトン
 */
