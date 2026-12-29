#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_SECOND_ROW_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_SECOND_ROW_CPP

#include "../../fps/internal/ntt_base.cpp"
#include "../modular/powk_all.cpp"

inline vector<mint> stirling_second_row(long long n, int k) {
    assert(n >= 0 && 0 <= k && k < (1 << 22));
    if (k == 0) return {mint(n == 0)};
    if (n) n = (n - 1) % (ntt_mod - 1) + 1;
    if (n <= 64) {
        vector<mint> a(k + 1);
        a[0] = 1;
        for (int i = 1; i <= n; ++i) {
            for (int j = min(i, k); j > 0; --j)
                a[j].val = (1ULL * j * a[j].val + a[j - 1].val) % ntt_mod;
            a[0] = 0;
        }
        return a;
    }
    int m = int(min(n, 1LL * k)), h = 0;
    while ((1 << h) < 2 * m) ++h;
    int overlap = 2 * m - (1 << (h - 1));
    if (m > 2 && 1LL * overlap * overlap <= 2 * m) --h;
    int length = 1 << h;
    vector<mint> a;
    a.reserve(max(length, k + 1));
    a.resize(length);
    powk_all_detail::build(a, m, n % (ntt_mod - 1));
    static thread_local vector<mint> b;
    if (b.capacity() < unsigned(length)) vector<mint>().swap(b);
    b.assign(length, 0);
    mint f = 1, g = 1;
    for (int j = 2; j <= m; j += 2) {
        f *= mint::raw(j);
        g *= mint::raw(j - 1);
    }
    if (m & 1) g *= mint::raw(m);
    mint sqrt_length = mint::raw(1 << (h / 2));
    if (h & 1) sqrt_length *= ntt.root_pow2(3) + ntt.iroot_pow2(3);
    f = (f * g * sqrt_length).inv();
    int j = m;
    if (j & 1) {
        a[j] *= f;
        f *= mint::raw(j);
        --j;
    }
    for (; j > 0; j -= 2) {
        mint x = mint::raw(j);
        g = f * x;
        a[j] *= f;
        a[j - 1] *= g;
        b[j] = f;
        b[j - 1] = -g;
        f *= x * mint::raw(j - 1);
    }
    b[0] = f;
    b[m] = 0;
    vector<mint> low(max(0, 2 * m - length));
    for (int i = 1; i < int(low.size()); ++i) {
        for (int j = 1; j <= i; ++j) low[i] += a[j] * b[i - j];
        low[i] *= mint::raw(length);
    }
    ntt.transform(a, 0);
    ntt.transform(b, 0);
    for (int i = 0; i < length; ++i) a[i] *= b[i];
    ntt.transform(a, 1);
    copy(low.begin(), low.end(), a.begin());
    a.resize(m + 1);
    a.resize(k + 1);
    return a;
}

#endif

/**
 * @brief 第二種Stirling数の列
 */
