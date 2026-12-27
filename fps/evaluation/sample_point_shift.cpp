#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_SAMPLE_POINT_SHIFT_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_SAMPLE_POINT_SHIFT_CPP

#include "../internal/ntt_base.cpp"
#include "sample_point_eval.cpp"

namespace sample_point_shift_detail {
    inline mint reciprocals(vector<mint>& b, int x, int size, int count) {
        for (int i = 0; i < min(size, 4); ++i) b[i] = mint::raw(x + i);
        for (int i = 4; i < size; ++i) b[i] = b[i - 4] * mint::raw(x + i);
        mint product = 1;
        for (int i = max(0, count - 4); i < count; ++i) product *= b[i];
        mint inv[4], prefix[4], last = 1;
        int begin = max(0, size - 4);
        for (int i = begin; i < size; ++i) {
            prefix[i % 4] = last;
            last *= b[i];
        }
        last = last.inv();
        for (int i = size - 1; i >= begin; --i) {
            inv[i % 4] = last * prefix[i % 4];
            last *= b[i];
        }
        for (int i = size - 1; i >= 4; --i) {
            b[i] = inv[i % 4] * b[i - 4];
            inv[i % 4] *= mint::raw(x + i);
        }
        copy_n(inv, min(size, 4), b.begin());
        return product;
    }

    inline const vector<mint>& inverse_factorials(int n) {
        static thread_local vector<mint> table{1};
        int old = table.size();
        if (n > old) {
            mint product = 1;
            for (int i = old; i < n; ++i) product *= mint::raw(i);
            table.resize(n);
            table[n - 1] = table[old - 1] / product;
            for (int i = n - 1; i > old; --i) table[i - 1] = table[i] * mint::raw(i);
        }
        return table;
    }

    inline void differences(const vector<mint>& ys, int c, int m, mint* result) {
        int n = ys.size();
        mint d[16], choose[16];
        copy_n(ys.begin(), n, d);
        for (int j = 1; j < n; ++j) {
            for (int i = n - 1; i >= j; --i) d[i] -= d[i - 1];
        }
        const auto& inv = inverse_factorials(n);
        mint numerator = 1;
        for (int i = 1; i < n; ++i) {
            numerator *= mint::raw(c - i + 1);
            choose[i] = numerator * inv[i];
        }
        for (int i = 0; i < n; ++i) {
            for (int j = 1; j < n - i; ++j) d[i] += choose[j] * d[i + j];
        }
        for (int j = 0; j < m; ++j) {
            result[j] = d[0];
            for (int i = 1; i < n; ++i) d[i - 1] += d[i];
        }
    }

    inline void extrapolate(const vector<mint>& ys, int c, int m, mint* result) {
        int n = ys.size(), k = min(n, m);
        if (n <= 16) return differences(ys, c, m, result);
        if (m <= 2) {
            for (int i = 0; i < m; ++i) result[i] = sample_point_eval(ys, mint::raw(c + i));
            return;
        }
        assert(k <= (1 << 22));
        int len = 1;
        while (len < min({n + m - 1, max(512, 8 * k), 1 << 23})) len *= 2;
        if (len >= 512 && n + m - 1 <= len / 2 + len / 8) len /= 2;
        int width = n <= m ? n : min(n, len - m + 1);
        int x = c - n + 1;
        vector<mint> a(len), b(len), sum;
        if (n > width) sum.resize(len);
        mint weight = 1, scale = ntt_inv_size(len);
        for (int s = 0; s < n; s += width) {
            int count = min(width, n - s);
            if (n <= 4096) {
                const auto& inv = inverse_factorials(n);
                for (int i = 0; i < count; ++i) {
                    int j = s + i;
                    mint value = ys[n - 1 - j] * inv[j] * inv[n - 1 - j];
                    a[width - 1 - i] = j % 2 ? -value : value;
                }
            } else {
                mint den = 1;
                for (int i = count - 1; i >= 0; --i) {
                    a[width - 1 - i] = ys[n - 1 - s - i] * den;
                    if (s + i) den *= mint::raw(s + i);
                }
                mint inv = den.inv();
                scale *= inv;
                weight *= inv;
                for (int i = 0; i < count; ++i) {
                    a[width - 1 - i] *= weight;
                    weight *= -mint::raw(n - 1 - s - i);
                }
            }
            fill(a.begin(), a.begin() + width - count, mint(0));
            fill(a.begin() + width, a.end(), mint(0));
            ntt.transform(a, 0);
            for (int t = 0; t < m; t += len - width + 1) {
                int take = min(m - t, len - width + 1);
                mint product = reciprocals(b, x + s + t, count + take - 1, count);
                if (n > width) scale *= product;
                if (!s) {
                    result[t] = n > width ? mint(1) : product * scale;
                    for (int j = 1; j < take; ++j) {
                        result[t + j] = result[t + j - 1] * (b[j - 1] * mint::raw(c + t + j));
                    }
                }
                ntt.transform(b, 0);
                if (n > width) {
                    for (int i = 0; i < len; ++i) sum[i] += a[i] * b[i];
                } else {
                    for (int i = 0; i < len; ++i) b[i] *= a[i];
                    ntt.transform(b, 1);
                    for (int j = 0; j < take; ++j) result[t + j] *= b[width - 1 + j];
                }
            }
        }
        if (n > width) {
            ntt.transform(sum, 1);
            for (int j = 0; j < m; ++j) result[j] *= sum[width - 1 + j] * scale;
        }
    }
}

inline vector<mint> sample_point_shift(const vector<mint>& ys, mint c, int m = -1) {
    assert(ys.size() <= ntt_mod);
    int n = ys.size();
    if (m == -1) m = n;
    if (m <= 0) return {};
    if (n < 2) return vector<mint>(m, n ? ys[0] : mint(0));
    vector<mint> result(m);
    for (int i = 0, x = c.val; i < m;) {
        int count = min(m - i, (x < n ? n : ntt_mod) - x);
        if (x < n) copy_n(ys.begin() + x, count, result.begin() + i);
        else {
            if (n > (1 << 22)) count = min(count, 1 << 22);
            sample_point_shift_detail::extrapolate(ys, x, count, result.data() + i);
        }
        i += count;
        x += count;
        if (x == ntt_mod) x = 0;
    }
    return result;
}

#endif

/**
 * @brief 標本点シフト(Sample Point Shift)
 */
