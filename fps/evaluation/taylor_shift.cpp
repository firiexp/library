#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_TAYLOR_SHIFT_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_TAYLOR_SHIFT_CPP

#include "../internal/poly.cpp"

inline poly taylor_shift(poly f, mint c) {
    int n = f.size() - 1, k = 1;
    assert(n < (1 << 22));
    if (!c.val) return f;
    while (n > 0 && !f[n].val) --n;
    if (n < 48) {
        for (int i = n; i > 0; --i)
            for (int j = i; j <= n; ++j) f[j - 1] += c * f[j];
        return f;
    }
    while (k < 2 * n) k *= 2;
    vector<mint> a(k), b(k);
    mint x = 1, y = ntt_inv_size(k);
    for (int i = 0; i <= n; ++i) {
        a[n - i] = x * f[i];
        b[i] = y;
        x *= i + 1;
        y *= c;
    }
    x = x.inv();
    for (int i = n; i >= 0; --i) {
        x *= i + 1;
        b[i] *= x;
        if (i < n) f[i] = x;
    }
    ntt.transform(a, 0);
    ntt.transform(b, 0);
    for (int i = 0; i < k; ++i) a[i] *= b[i];
    ntt.transform(a, 1);
    for (int i = 0; i < n; ++i) f[i] *= a[n - i];
    return f;
}

#endif

/**
 * @brief Taylor Shift
 */
