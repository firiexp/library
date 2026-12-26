#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_MULTIVARIATE_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_MULTIVARIATE_CONVOLUTION_CPP

#include "../../fps/internal/poly.cpp"

inline vector<mint> multivariate_convolution(const vector<int>& shape, const vector<mint>& a,
                                      const vector<mint>& b) {
    int n = 1;
    vector<int> strides;
    for (int radix : shape) {
        assert(radix > 0 && n <= (1 << 22) / radix);
        if (radix == 1) continue;
        n *= radix;
        strides.push_back(n);
    }
    assert(a.size() == size_t(n) && b.size() == size_t(n));
    if (n == 1) return {a[0] * b[0]};

    if (strides.size() == 1) {
        poly result(a);
        result *= poly(b);
        result.cut(n);
        return std::move(result.v);
    }

    strides.pop_back();
    int length = 1;
    while (length < n) length *= 2;
    int shift = 1, samples = (int)strides.size() + 2;
    for (int s : strides) {
        shift += (length + s - 1) / s;
        samples += length % s != 0;
    }

    auto powers = [&](mint base) {
        mint step = base.pow(shift), carry = base.pow(length).inv();
        vector<mint> p(n, step);
        p[0] = 1;
        for (int s : strides) {
            for (int i = s; i < n; i += s) p[i] *= carry;
        }
        for (int i = 1; i < n; ++i) p[i] *= p[i - 1];
        return p;
    };
    auto ratio = powers(ntt_root);
    auto scale = powers(mint(ntt_root).pow(samples - 1).inv());
    mint step = mint(ntt_root).pow(length);
    vector<mint> points(samples, mint(1));
    for (int i = 1; i < samples; ++i) points[i] = points[i - 1] * step;
    vector<mint> result(n), left(length), right(length);
    for (int r = 0; r < samples; ++r) {
        mint numerator = ntt_inv_size(length), denominator = 1;
        for (int j = 0; j < samples; ++j) if (r != j) {
            numerator *= points[j];
            denominator *= points[j] - points[r];
        }
        mint weight = numerator / denominator;
        for (int i = 0; i < n; ++i) {
            left[i] = a[i] * scale[i];
            right[i] = b[i] * scale[i];
            scale[i] *= ratio[i];
        }
        fill(left.begin() + n, left.end(), mint(0));
        fill(right.begin() + n, right.end(), mint(0));
        ntt.transform(left, 0);
        ntt.transform(right, 0);
        for (int i = 0; i < length; ++i) left[i] *= right[i];
        ntt.transform(left, 1);
        for (int i = 0; i < n; ++i) result[i] = result[i] * ratio[i] + left[i] * weight;
    }
    return result;
}

#endif

/**
 * @brief 多次元配列の打ち切り畳み込み
 */
