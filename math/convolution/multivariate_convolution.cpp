#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_MULTIVARIATE_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_MULTIVARIATE_CONVOLUTION_CPP

#include "../../fps/core/ntt.cpp"

vector<mint> multivariate_convolution(const vector<int>& shape, const vector<mint>& a,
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

    int dimensions = strides.size();
    vector<int> rank(n);
    for (int stride : strides) {
        for (int i = stride; i < n; i += stride) ++rank[i];
    }
    for (int i = 1; i < n; ++i) rank[i] = (rank[i - 1] + rank[i]) % dimensions;

    int length = 1;
    while (length < 2 * n - 1) length *= 2;
    vector<vector<mint>> left(dimensions, vector<mint>(length));
    vector<vector<mint>> right(dimensions, vector<mint>(length));
    for (int i = 0; i < n; ++i) {
        left[rank[i]][i] = a[i];
        right[rank[i]][i] = b[i];
    }
    for (int r = 0; r < dimensions; ++r) {
        ntt.transform(left[r], 0);
        ntt.transform(right[r], 0);
    }

    vector<mint> column(dimensions), product(2 * dimensions);
    for (int i = 0; i < length; ++i) {
        for (int r = 0; r < dimensions; ++r) column[r] = right[r][i];
        fill(product.begin(), product.end(), mint(0));
        for (int r = 0; r < dimensions; ++r) {
            mint x = left[r][i];
            for (int s = 0; s < dimensions; ++s) product[r + s] += x * column[s];
        }
        for (int r = 0; r < dimensions; ++r) left[r][i] = product[r] + product[r + dimensions];
    }

    for (auto& row : left) ntt_ifft(row);
    vector<mint> result(n);
    for (int i = 0; i < n; ++i) result[i] = left[rank[i]][i];
    return result;
}

#endif

/**
 * @brief 多次元配列の打ち切り畳み込み
 */
