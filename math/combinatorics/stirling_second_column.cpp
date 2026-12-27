#ifndef FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_SECOND_COLUMN_CPP
#define FIRIEXP_LIBRARY_MATH_COMBINATORICS_STIRLING_SECOND_COLUMN_CPP

#include "../../fps/internal/ntt_base.cpp"

namespace stirling_detail {
inline constexpr int seed = 32, direct = 48;

inline vector<mint> denominator(int k) {
    int bits = 0, d = k;
    while (d > 48) {
        d /= 2;
        ++bits;
    }
    vector<mint> f(d + 1);
    f[0] = 1;
    for (int i = 1; i <= d; ++i)
        for (int j = i; j; --j) f[j] -= mint::raw(i) * f[j - 1];
    vector<mint> a, b;
    while (bits) {
        int w = 1;
        while (w < 2 * d) w *= 2;
        a.assign(w, mint(0));
        b.assign(w, mint(0));
        mint fact = 1, c = 1;
        for (int i = 0; i <= d; ++i) {
            if (i) fact *= mint::raw(i);
            a[d - i] = f[d - i] * fact;
            b[i] = c;
            c *= mint(-d);
        }
        mint inv = fact.inv(), scale = inv * ntt_inv_size(w);
        for (int i = d; i >= 0; --i) {
            b[i] *= scale;
            scale *= mint::raw(i);
        }
        ntt.transform(a, 0);
        ntt.transform(b, 0);
        for (int i = 0; i < w; ++i) a[i] *= b[i];
        ntt.transform(a, 1);
        a[0] = 1;
        for (int i = 1; i <= d; ++i) {
            inv *= mint::raw(d - i + 1);
            a[i] *= inv;
        }
        fill(a.begin() + d + 1, a.end(), mint(0));
        mint last = f[d] * a[d];
        f.resize(w);
        ntt.transform(a, 0);
        ntt.transform(f, 0);
        for (int i = 0; i < w; ++i) f[i] *= a[i];
        ntt.transform(f, 1);
        d *= 2;
        f.resize(d + 1);
        f[0] = 1;
        f[d] = last;
        scale = ntt_inv_size(w);
        for (int i = 1; i < d; ++i) f[i] *= scale;
        --bits;
        if ((k >> bits) & 1) {
            ++d;
            f.emplace_back();
            for (int j = d; j; --j) f[j] -= mint::raw(d) * f[j - 1];
        }
    }
    return f;
}

inline void ordinary(mint *out, int n, int k) {
    auto q = denominator(k);
    for (int i = 1; i < min(n, seed); ++i) {
        mint t = 0;
        for (int j = 1; j <= min(i, k); ++j) t -= q[j] * out[i - j];
        out[i] = t;
    }
    vector<mint> f, g, x;
    for (int d = seed; d < n; d *= 2) {
        int rest = n - d;
        int w = rest <= d / 4 ? d : 2 * d;
        f.assign(q.begin(), q.begin() + min(w, k + 1));
        f.resize(w);
        g.assign(out, out + d);
        g.resize(w);
        ntt.transform(f, 0);
        ntt.transform(g, 0);
        x.resize(w);
        mint scale = ntt_inv_size(w);
        scale *= -scale;
        for (int i = 0; i < w; ++i) x[i] = f[i] * g[i];
        if (w == d) {
            ntt_ifft(x);
            x[0] -= 1;
            w = 1;
            while (w < 2 * rest - 1) w *= 2;
            g.assign(out, out + rest);
            g.resize(w);
            ntt.transform(g, 0);
            if (k >= d) {
                f.assign(q.begin() + d, q.begin() + min(k + 1, n));
                f.resize(w);
                ntt.transform(f, 0);
                for (int i = 0; i < w; ++i) f[i] *= g[i];
                ntt_ifft(f);
                for (int i = 0; i < rest; ++i) x[i] += f[i];
            }
            x.resize(rest);
            x.resize(w);
            ntt.transform(x, 0);
            for (int i = 0; i < w; ++i) x[i] *= g[i];
            ntt.transform(x, 1);
            scale = -ntt_inv_size(w);
            for (int i = 0; i < rest; ++i) out[d + i] = x[i] * scale;
            return;
        }
        int pos = d;
        for (;;) {
            ntt.transform(x, 1);
            fill(x.begin(), x.begin() + d, mint(0));
            ntt.transform(x, 0);
            for (int i = 0; i < w; ++i) x[i] *= g[i];
            ntt.transform(x, 1);
            for (int i = 0; i < min(d, n - pos); ++i) out[pos + i] = x[d + i] * scale;
            if (d < k) break;
            pos += d;
            if (pos >= n) return;
            copy_n(out + pos - d, d, x.begin());
            fill(x.begin() + d, x.end(), mint(0));
            ntt.transform(x, 0);
            for (int i = 0; i < w; ++i) x[i] *= f[i];
        }
    }
}

struct Factorials {
    vector<mint> fact, inv;
    explicit Factorials(int m) : fact(2 * m), inv(m) {
        mint f = 1;
        for (int i = 1; i < 2 * m; ++i) f *= mint::raw(i);
        f = f.inv();
        for (int i = 2 * m - 1; i > 0; --i) {
            fact[i] = f;
            f *= mint::raw(i);
        }
        fact[0] = 1;
        for (int i = 1; i < m; ++i) {
            inv[i] = f * fact[i];
            f *= mint::raw(i);
        }
    }
};

inline vector<mint> even_power(const Factorials &table, int m, int k) {
    const auto &fact = table.fact;
    const auto &inv = table.inv;
    vector<mint> g(m), h;
    auto start = [&](vector<mint> &a, mint e) {
        a[0] = 1;
        for (int i = 1; i < (m <= direct ? m : seed); ++i) {
            mint t = 0;
            mint c = e + 1 - mint::raw(i);
            for (int j = 1; j <= i; ++j) {
                t += c * fact[2 * j + 1] * a[i - j];
                c += e + 1;
            }
            a[i] = t * inv[i];
        }
    };
    start(g, k);
    if (m <= direct) return g;
    h.resize(m);
    start(h, -k - 1);
    vector<mint> f, df, a, b, work;
    for (int d = seed; d < m; d *= 2) {
        int w = 2 * d, end = min(m, w);
        f.resize(w);
        df.resize(w);
        for (int i = 0; i < end; ++i) {
            f[i] = fact[2 * i + 1];
            df[i] = f[i] * mint::raw(i);
        }
        a.assign(g.begin(), g.begin() + d);
        a.resize(w);
        b.assign(h.begin(), h.begin() + d);
        b.resize(w);
        ntt.transform(f, 0);
        ntt.transform(df, 0);
        ntt.transform(a, 0);
        ntt.transform(b, 0);
        mint z = ntt_inv_size(w);
        z *= z * z;
        auto lift = [&](vector<mint> &v, mint e, const vector<mint> &u, const vector<mint> &r) {
            work.resize(w);
            for (int i = 0; i < d; ++i) work[i] = v[i] * mint::raw(i);
            fill(work.begin() + d, work.end(), mint(0));
            ntt.transform(work, 0);
            for (int i = 0; i < w; ++i) work[i] = e * df[i] * u[i] - f[i] * work[i];
            ntt.transform(work, 1);
            fill(work.begin(), work.begin() + d, mint(0));
            ntt.transform(work, 0);
            for (int i = 0; i < w; ++i) work[i] *= r[i];
            ntt.transform(work, 1);
            fill(work.begin(), work.begin() + d, mint(0));
            for (int i = d; i < end; ++i) work[i] *= inv[i];
            ntt.transform(work, 0);
            for (int i = 0; i < w; ++i) work[i] *= u[i];
            ntt.transform(work, 1);
            for (int i = d; i < end; ++i) v[i] = work[i] * z;
        };
        lift(g, k, a, b);
        if (w < m) lift(h, -k - 1, b, a);
    }
    return g;
}

inline void centered(mint *out, int length, int k, const Factorials &table) {
    int m = (length + 1) / 2;
    const auto &fact = table.fact;
    auto g = even_power(table, m, k);
    if (m <= direct) {
        mint t = 1;
        for (int i = 0; i < length; ++i) {
            out[i] = t * fact[i];
            t *= mint::raw(k);
        }
        for (int i = length - 1; i; --i) {
            mint sum = out[i];
            for (int j = 1; 2 * j <= i; ++j) sum += g[j] * out[i - 2 * j];
            out[i] = sum;
        }
    } else {
        while (m) {
            int p = 1;
            while (p < m) p *= 2;
            if (2 * m - 1 - p > p / 8) p *= 2;
            int overlap = max(0, 2 * m - 1 - p);
            vector<mint> head(g.begin(), g.begin() + overlap);
            g.resize(p);
            ntt.transform(g, 0);
            vector<mint> x(p);
            mint t = ntt_inv_size(p), sq = mint(k) * k;
            for (int parity = 0; parity < 2; ++parity) {
                mint c = parity ? t * k : t;
                for (int i = 0; i < m; ++i) {
                    x[i] = c * fact[2 * i + parity];
                    c *= sq;
                }
                fill(x.begin() + m, x.end(), mint(0));
                ntt.transform(x, 0);
                for (int i = 0; i < p; ++i) x[i] *= g[i];
                ntt.transform(x, 1);
                for (int i = 2 * overlap + parity; i < min(length, 2 * m); i += 2) out[i] = x[i / 2];
            }
            g.swap(head);
            m = overlap;
        }
    }
    mint scale = 1;
    for (int i = 1; i < length; ++i) {
        scale *= mint::raw(k + i) * mint::raw(ntt_mod / 2 + 1);
        out[i] *= scale;
    }
}
}

inline vector<mint> stirling_second_column(int n, int k) {
    assert(0 <= n && n < (1 << NTT::max_base) && k >= 0);
    vector<mint> result(n + 1);
    if (k == 0) result[0] = 1;
    if (k == 0 || k > n) return result;
    result[k] = 1;
    int length = n - k + 1;
    if (length == 1) return result;
    if (length == 2) {
        result[n] = mint(n) * k * mint::raw(ntt_mod / 2 + 1);
    } else if (k <= 3 || (k <= 12 && length <= 2 * stirling_detail::seed)) {
        fill(result.begin() + k, result.end(), mint(1));
        for (int i = 2; i <= k; ++i)
            for (int j = k + 1; j <= n; ++j) result[j] += mint::raw(i) * result[j - 1];
    } else if (k <= length && length > 2 * stirling_detail::seed) {
        stirling_detail::ordinary(result.data() + k, length, k);
    } else if (length <= 2 * stirling_detail::direct) {
        static const stirling_detail::Factorials small(min(stirling_detail::direct, 1 << (NTT::max_base - 1)));
        stirling_detail::centered(result.data() + k, length, k, small);
    } else {
        stirling_detail::centered(result.data() + k, length, k, stirling_detail::Factorials((length + 1) / 2));
    }
    return result;
}

#endif

/**
 * @brief 第二種Stirling数(k固定)
 */
