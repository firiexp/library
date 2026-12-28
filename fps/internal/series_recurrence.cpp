#ifndef FIRIEXP_LIBRARY_FPS_INTERNAL_SERIES_RECURRENCE_CPP
#define FIRIEXP_LIBRARY_FPS_INTERNAL_SERIES_RECURRENCE_CPP

#include "series_inverse.cpp"

namespace series_recurrence_detail {
inline void inverses(mint *y, int n) {
    assert(1 <= n && n <= ntt_mod);
    if (n >= 2) y[1] = 1;
    for (int i = 2; i < n; ++i) y[i] = mint::raw(ntt_mod - ntt_mod / i) * y[ntt_mod % i];
}

template<bool Weighted = false>
inline void solve(mint *y, const mint *a, int n, int k = 0) {
    assert(1 <= n && n <= ntt_mod && n <= (1 << 23) && a[0] == mint(0));
    assert(!Weighted || (1 <= k && k <= ntt_mod - n));
    auto weight = [&](int i) {
        if constexpr (Weighted) return y[i] * mint::raw(k + i);
        else return y[i];
    };
    constexpr ull bound = ntt_mod - 1;
    constexpr int blocks = ~0ULL / (bound * bound) >= 16 ? 16 : 4;
    int m = 1;
    while (1LL * m * (blocks + 1) < n) m *= 2;
    if (n <= 64 || m * 2 > (1 << NTT::max_base)) {
        y[0] = 1;
        for (int i = 1; i < n; ++i) {
            mint sum = 0;
            for (int j = 0; j < i; ++j) sum += a[i - j] * weight(j);
            y[i] = y[i] * sum;
        }
        return;
    }

    solve<Weighted>(y, a, m, k);
    int d = 2 * m, last = (n - 1) / m;
    vector<vector<mint>> f(last), g(last);
    vector<mint> p, q, x(d);
    mint scale = ntt_inv_size(d);
    scale *= scale * scale;
    q.resize(d);
    inverse(q.data(), m, [&](mint *out, int l, int r) { copy(y + l, y + r, out); });
    if constexpr (Weighted) {
        mint unit = mint::raw(k).inv();
        for (int i = 1; i < m; ++i) q[i] *= mint(1) - mint::raw(i) * unit;
        p.resize(d);
        copy_n(y, m, p.begin());
        ntt.transform(p, 0);
    }
    ntt.transform(q, 0);
    constexpr int chunk = 1024;
    ull sum[chunk];
    for (int b = 0, l = m; b < last; ++b, l += m) {
        int r = min(m, n - l);
        f[b].resize(d);
        copy_n(a + l, r, f[b].begin());
        copy_n(a + l - m, m, f[b].begin() + m);
        g[b].resize(d);
        for (int i = 0; i < m; ++i) g[b][i] = weight(l - m + i);
        ntt.transform(f[b], 0);
        ntt.transform(g[b], 0);
        for (int left = 0; left < d; left += chunk) {
            int len = min(chunk, d - left);
            for (int j = 0; j < len; ++j) sum[j] = ull(f[0][left + j].val) * g[b][left + j].val;
            for (int t = 1; t <= b; ++t) {
                auto u = f[t].data() + left, v = g[b - t].data() + left;
                for (int j = 0; j < len; ++j) sum[j] += ull(u[j].val) * v[j].val;
            }
            for (int j = 0; j < len; ++j) x[left + j].val = sum[j] % ntt_mod;
        }
        ntt.transform(x, 1);
        auto multiply = [&](const vector<mint> &z) {
            fill(x.begin() + r, x.end(), mint(0));
            ntt.transform(x, 0);
            for (int j = 0; j < d; ++j) x[j] *= z[j];
            ntt.transform(x, 1);
        };
        multiply(q);
        for (int j = 0; j < r; ++j) x[j] *= y[l + j];
        multiply(Weighted ? p : g[0]);
        for (int i = 0; i < r; ++i) y[l + i] = x[i] * scale;
    }
}
}

#endif

/**
 * @brief 微分方程式からの係数の列挙
 */
