#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_COLUMN_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_FIRST_COLUMN_CPP

#include "../../fps/internal/series_recurrence.cpp"

inline vector<mint> stirling_first_column(int n, int k) {
    assert(0 <= n && n < (1 << 23) && n < ntt_mod && k >= 0);
    vector<mint> result(n + 1);
    if (k > n) return result;
    result[k] = 1;
    if (k == 0 || k == n) return result;
    int length = n - k + 1;
    mint *y = result.data() + k;
    if (k <= 24) {
        int grouped = k / 4 * 4;
        for (int j = 1; j <= grouped; j += 4) {
            mint a = 1, b = 1, c = 1, d = 1;
            for (int i = 1; i < length; ++i) {
                int p = i + j - 1;
                a = y[i] - mint::raw(p) * a;
                b = a - mint::raw(p + 1) * b;
                c = b - mint::raw(p + 2) * c;
                y[i] = d = c - mint::raw(p + 3) * d;
            }
        }
        for (int j = grouped + 1; j <= k; ++j)
            for (int i = 1; i < length; ++i) y[i] -= mint::raw(i + j - 1) * y[i - 1];
        return result;
    }
    series_recurrence_detail::inverses(y, length);
    vector<mint> a(length);
    mint next = mint::raw(length).inv();
    for (int i = length - 1; i >= 1; --i) {
        a[i] = y[i] - next;
        next = y[i];
    }
    series_recurrence_detail::solve<true>(y, a.data(), length, k);
    mint scale = 1;
    for (int i = 1; i < length; i += 2) {
        mint t = mint::raw(ntt_mod - k - i);
        y[i] *= scale * t;
        if (i + 1 == length) break;
        scale *= t * mint::raw(ntt_mod - k - i - 1);
        y[i + 1] *= scale;
    }
    return result;
}

#endif

/**
 * @brief 符号付き第一種Stirling数(k固定)
 */
