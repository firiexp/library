#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_PARTITION_NUMBERS_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_PARTITION_NUMBERS_CPP

#include "../../fps/internal/series_inverse.cpp"

inline vector<mint> partition_numbers(int n) {
    assert(0 <= n && n < (1 << 23));
    vector<int> shift;
    for (int k = 1; 1LL * k * (3 * k - 1) / 2 <= n; ++k) {
        int i = 1LL * k * (3 * k - 1) / 2;
        shift.push_back(i);
        if (i + k <= n) shift.push_back(i + k);
    }
    vector<mint> y(n + 1);
    int d = 1;
    while (2 * d <= n + 1) d *= 2;
    if (1ULL * (n + 1 - d) * shift.size() > 32ULL * d) d = n + 1;
    if (n < 256 || d > (1 << NTT::max_base)) d = 1;
    series_recurrence_detail::inverse(y.data(), d, [&](mint *out, int l, int r) {
        if (l == 0) out[0] = 1;
        for (int j = 0; j < int(shift.size()) && shift[j] < r; ++j)
            if (shift[j] >= l) out[shift[j] - l] = j & 2 ? 1 : -1;
    });
    for (int i = d; i <= n; ++i) {
        long long sum = 0;
        for (int j = 0; j < int(shift.size()) && shift[j] <= i; ++j) {
            long long x = y[i - shift[j]].val;
            sum += j & 2 ? -x : x;
        }
        y[i] = mint(sum);
    }
    return y;
}

#endif

/**
 * @brief 整数の分割数
 */
