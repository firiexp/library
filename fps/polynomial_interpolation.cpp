#ifndef FIRIEXP_LIBRARY_FPS_POLYNOMIAL_INTERPOLATION_CPP
#define FIRIEXP_LIBRARY_FPS_POLYNOMIAL_INTERPOLATION_CPP

#include "multipoint_evaluation.cpp"

poly MultipointEvaluator::interpolate(const vector<mint> &ys) {
    int m = (int)xs.size();
    assert(m == (int)ys.size());
    if (m == 0) return poly();
    if (m == 1) return poly(vector<mint>{ys[0]});
    build();
    if (inverse_weights.empty()) {
        vector<mint> w = eval(prod[1].diff());
        vector<mint> prefix(m + 1, mint(1));
        for (int i = 0; i < m; ++i) prefix[i + 1] = prefix[i] * w[i];
        assert(prefix[m] != mint(0));
        mint inverse = prefix[m].inv();
        inverse_weights.resize(m);
        for (int i = m - 1; i >= 0; --i) {
            inverse_weights[i] = prefix[i] * inverse;
            inverse *= w[i];
        }
    }
    auto interpolate = [&](auto &&self, int i) -> poly {
        if (i >= n) return poly(vector<mint>{ys[i - n] * inverse_weights[i - n]});
        poly left = self(self, i << 1);
        if (prod[i << 1 | 1].v.empty()) return left;
        poly right = self(self, i << 1 | 1);
        const poly &a = prod[i << 1], &b = prod[i << 1 | 1];
        if (min(left.size(), right.size()) <= 48) {
            left *= b;
            right *= a;
            left += right;
            return left;
        }
        int count = left.size() + right.size(), length = 1;
        while (length < count) length <<= 1;
        left.v.resize(length);
        right.v.resize(length);
        poly factor = b.pre(length);
        ntt.transform(left.v, 0);
        ntt.transform(factor.v, 0);
        for (int j = 0; j < length; ++j) left[j] *= factor[j];
        factor.v.assign(a.v.begin(), a.v.end());
        factor.v.resize(length);
        ntt.transform(right.v, 0);
        ntt.transform(factor.v, 0);
        for (int j = 0; j < length; ++j) left[j] += right[j] * factor[j];
        ntt_ifft(left.v);
        left.v.resize(count);
        return left;
    };
    return interpolate(interpolate, 1);
}

poly polynomial_interpolation(const vector<mint> &xs, const vector<mint> &ys) {
    return MultipointEvaluator(xs).interpolate(ys);
}

#endif

/**
 * @brief 多項式補間(Polynomial Interpolation)
 */
