#ifndef FIRIEXP_LIBRARY_MATH_MODULAR_BATCH_INVERSE_CPP
#define FIRIEXP_LIBRARY_MATH_MODULAR_BATCH_INVERSE_CPP

template<class Mint>
inline vector<Mint> batch_inverse(const vector<Mint>& a) {
    if (a.empty()) return {};
    constexpr size_t width = 8;
    size_t n = a.size(), k = n < width ? n : width;
    vector<Mint> result(n);
    Mint lane[width];
    for (size_t i = 0; i < k; ++i) lane[i] = a[i];
    for (size_t i = k; i < n; ++i) {
        result[i] = lane[i % width];
        lane[i % width] *= a[i];
    }
    Mint product = lane[0];
    for (size_t i = 1; i < k; ++i) {
        result[i] = product;
        product *= lane[i];
    }
    Mint inverse = product.inv();
    for (size_t i = k; --i;) {
        result[i] *= inverse;
        inverse *= lane[i];
    }
    result[0] = inverse;
    for (size_t i = n; i-- > k;) {
        result[i] *= result[i % width];
        result[i % width] *= a[i];
    }
    return result;
}

#endif

/**
 * @brief 配列内の全ての要素の逆元
 */
