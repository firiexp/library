#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_BELL_NUMBERS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_BELL_NUMBERS_CPP

#include "../../fps/internal/series_recurrence.cpp"

inline vector<mint> bell_numbers(int n) {
    assert(0 <= n && n < (1 << 23) && n < ntt_mod);
    vector<mint> a(n + 1), y(n + 1);
    series_recurrence_detail::inverses(y.data(), n + 1);
    if (n) a[1] = 1;
    for (int i = 2; i <= n; i += 2) {
        a[i] = a[i - 1] * y[i - 1];
        if (i < n) a[i + 1] = a[i - 1] * (y[i - 1] * y[i]);
    }
    series_recurrence_detail::solve<>(y.data(), a.data(), n + 1);
    mint f = 1;
    for (int i = 1; i <= n; i += 2) {
        y[i] *= f * mint::raw(i);
        if (i == n) break;
        f *= mint::raw(i) * mint::raw(i + 1);
        y[i + 1] *= f;
    }
    return y;
}

#endif

/**
 * @brief ベル数
 */
