#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_GEOMETRIC_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_GEOMETRIC_CPP

#include "../internal/poly.cpp"

inline vector<mint> multipoint_evaluation_geometric(const poly& f, mint a, mint r, int m) {
    assert(m >= 0);
    int n = f.size();
    if (m == 0 || n == 0) return vector<mint>(m);
    if (n == 1 || a == mint(0)) return vector<mint>(m, f[0]);
    if (r == mint(0)) {
        vector<mint> result(m, f[0]);
        result[0] = f.eval(a);
        return result;
    }
    if (m == 1 || r == mint(1)) return vector<mint>(m, f.eval(a));
    if (n <= 6 || m <= 4 || 1LL * n * m <= 768 || r == mint(-1)) {
        vector<mint> result(m);
        int count = r == mint(-1) ? 2 : m;
        mint b = a * r, step = r * r;
        int j = 0;
        for (; j + 1 < count; j += 2) {
            mint x = f[n - 1], y = x;
            for (int i = n - 2; i >= 0; --i) {
                x = x * a + f[i];
                y = y * b + f[i];
            }
            result[j] = x;
            result[j + 1] = y;
            a *= step;
            b *= step;
        }
        if (j < count) result[j] = f.eval(a);
        for (int i = count; i < m; ++i) result[i] = result[i % 2];
        return result;
    }
    int k = min(n, m);
    assert(k <= (1 << 22));
    long long total = 1LL * n + m - 1;
    int len = 1;
    while (len < min({total, 8LL * k, 1LL << 23})) len *= 2;
    if (max(n, m) <= len / 2 && total <= len / 2 + len / 8) len /= 2;
    struct Chirp {
        mint value, step, ratio;
        mint next() {
            mint x = value;
            value *= step;
            step *= ratio;
            return x;
        }
    };
    mint inv = r.inv();
    Chirp coeff{1, a, inv}, kernel{1, 1, r};
    Chirp scale{ntt_inv_size(len), 1, inv};
    vector<mint> fixed(len), work(len), result(m);
    auto multiply = [&] {
        ntt.transform(work, 0);
        for (int i = 0; i < len; ++i) work[i] *= fixed[i];
        ntt.transform(work, 1);
    };
    if (n <= len) {
        for (int i = 0; i < n; ++i) fixed[n - 1 - i] = f[i] * coeff.next();
        if (m <= len && total > len) {
            for (auto& x : work) x = kernel.next();
            int d = total - len;
            poly tail(d), delta(d);
            for (int i = 0; i < d; ++i) {
                tail[i] = fixed[i];
                delta[i] = kernel.next() - work[i];
            }
            tail *= delta;
            ntt.transform(fixed, 0);
            multiply();
            for (int i = 0; i < d; ++i) work[i] += tail[i] * mint(len);
            for (int j = 0; j < m; ++j) result[j] = work[(n - 1 + j) & (len - 1)] * scale.next();
            return result;
        }
        ntt.transform(fixed, 0);
        for (int start = 0; start < m;) {
            int width = min(m - start, len - n + 1);
            for (int i = 0; i < width; ++i) work[i] = kernel.next();
            Chirp overlap = kernel;
            for (int i = width; i < width + n - 1; ++i) work[i] = overlap.next();
            multiply();
            for (int j = 0; j < width; ++j) result[start + j] = work[n - 1 + j] * scale.next();
            start += width;
        }
    } else {
        int width = len - m + 1;
        for (auto& x : fixed) x = kernel.next();
        ntt.transform(fixed, 0);
        vector<mint> weight(width), step(m);
        for (auto& x : weight) x = coeff.next();
        mint x = a.pow(width), ratio = r.pow(width);
        for (auto& v : step) {
            v = x;
            x *= ratio;
        }
        for (int start = (n - 1) / width * width; start >= 0; start -= width) {
            int count = min(width, n - start);
            fill(work.begin(), work.begin() + width - count, mint(0));
            fill(work.begin() + width, work.end(), mint(0));
            for (int i = 0; i < count; ++i) work[width - 1 - i] = f[start + i] * weight[i];
            multiply();
            for (int j = 0; j < m; ++j) result[j] = result[j] * step[j] + work[width - 1 + j];
        }
        for (auto& v : result) v *= scale.next();
    }
    return result;
}

#endif

/**
 * @brief 等比数列上の多点評価
 */
