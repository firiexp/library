#ifndef FIRIEXP_LIBRARY_FPS_INTERNAL_SERIES_INVERSE_CPP
#define FIRIEXP_LIBRARY_FPS_INTERNAL_SERIES_INVERSE_CPP

#include "ntt_base.cpp"

namespace series_recurrence_detail {
template<class Coefficients>
inline void inverse(mint *y, int n, Coefficients coefficients) {
    assert(0 < n && n <= (1 << NTT::max_base));
    int length = 1;
    while (length < n) length *= 2;
    vector<mint> f, g;
    f.reserve(length);
    g.reserve(length);
    int d = min(32, n);
    f.resize(d);
    coefficients(f.data(), 0, d);
    assert(f[0] == mint(1));
    y[0] = 1;
    for (int i = 1; i < d; ++i) {
        mint x = 0;
        for (int j = 1; j <= i; ++j) x -= f[j] * y[i - j];
        y[i] = x;
    }
    auto multiply = [&] {
        ntt.transform(f, 0);
        for (int j = 0; j < int(f.size()); ++j) f[j] *= g[j];
        ntt.transform(f, 1);
    };
    auto product = [&](int off, int len, int k) {
        f.assign(len, mint(0));
        coefficients(f.data(), off, min(n, off + len));
        g.resize(len);
        copy_n(y, k, g.begin());
        if (off) fill(g.begin() + k, g.end(), mint(0));
        ntt.transform(g, 0);
        multiply();
    };
    for (; d < n; d *= 2) {
        int r = min(n - d, d), first = d;
        if (r <= d / 2) {
            product(0, d, d);
            f[0] -= mint(d);
            int h = 1;
            while (h < 2 * r) h *= 2;
            mint scale = ntt_inv_size(d) * mint(h);
            for (int j = 0; j < r; ++j) y[d + j] = f[j] * scale;
            product(d, h, r);
            for (int j = 0; j < r; ++j) f[j] += y[d + j];
            fill(f.begin() + r, f.end(), mint(0));
            first = 0;
        } else {
            product(0, 2 * d, d);
            fill(f.begin(), f.begin() + d, mint(0));
        }
        multiply();
        mint scale = ntt_inv_size(int(f.size()));
        scale *= -scale;
        for (int j = 0; j < r; ++j) y[d + j] = f[first + j] * scale;
    }
}
}

#endif

/**
 * @brief 定数項が 1 の形式的冪級数の逆数
 */
