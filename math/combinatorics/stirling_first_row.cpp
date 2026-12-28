#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_ROW_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_ROW_CPP

#include "../../fps/internal/ntt_base.cpp"

namespace stirling_first_detail {
inline vector<mint> build(int n, int sign) {
    assert(0 <= n && n < (1 << 23));
    int k = 1, split = 0, target = n;
    while (k < n) k *= 2;
    if (k > 64 && n - k / 2 <= 12) n = k = k / 2;
    while ((n >> split) > 48) ++split;
    vector<mint> row;
    row.reserve(max(k, target + 1));
    row.push_back(1);
    auto step = [&](int m) {
        mint c = sign * m;
        row.emplace_back(1);
        for (int i = m; i > 0; --i)
            row[i].val = (1ULL * c.val * row[i].val + row[i - 1].val) % ntt_mod;
        row[0] = 0;
    };
    for (int m = 0; m < (n >> split); ++m) step(m);
    vector<mint> a, b;
    if (split) {
        a.reserve(k);
        b.reserve(k);
    }
    while (split > 0) {
        int m = n >> split;
        --split;
        k = 1;
        while (k < 2 * m) k *= 2;
        row.resize(k);
        a.assign(k, 0);
        b.assign(k, 0);
        mint shift = sign * m, inv = ntt_inv_size(k);
        mint fact = 1, power = inv * inv;
        for (int i = 0; i < m; ++i) {
            a[m - i] = fact * row[i];
            b[i] = power;
            fact *= mint::raw(i + 1);
            power *= shift;
        }
        a[0] = fact;
        mint *inv_fact = row.data() + m;
        fact = fact.inv();
        b[m] = power * fact;
        for (int i = m - 1; i >= 0; --i) {
            fact *= mint::raw(i + 1);
            b[i] *= fact;
            inv_fact[i] = fact;
        }
        auto product = [&](vector<mint> &x, vector<mint> &y) {
            ntt.transform(x, 0);
            ntt.transform(y, 0);
            for (int i = 0; i < k; ++i) x[i] *= y[i];
            ntt.transform(x, 1);
        };
        product(a, b);
        for (int i = 0; i < m; ++i) b[i] = a[m - i] * inv_fact[i];
        b[m] = inv;
        fill(b.begin() + m + 1, b.end(), 0);
        fill(row.begin() + m + 1, row.end(), 0);
        product(row, b);
        row.resize(2 * m + 1);
        row[0] = 0;
        row.back() = 1;
        if ((n >> split) & 1) step(2 * m);
    }
    for (int i = n; i < target; ++i) step(i);
    return row;
}
}

inline vector<mint> stirling_first_row_unsigned(int n) {
    return stirling_first_detail::build(n, 1);
}

inline vector<mint> stirling_first_row(int n) {
    return stirling_first_detail::build(n, -1);
}

#endif

/**
 * @brief 第一種Stirling数の列
 */
