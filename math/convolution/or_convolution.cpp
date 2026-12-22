#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_OR_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_OR_CONVOLUTION_CPP

#include "../internal/bitwise_transform.cpp"

template<class T>
void subset_zeta_transform(vector<T> &v) {
    bitwise_transform_detail::transform<false, false>(v);
}

template<class T>
void subset_mobius_transform(vector<T> &v) {
    bitwise_transform_detail::transform<true, false>(v);
}

template<class T>
vector<T> or_convolution(vector<T> a, vector<T> b) {
    int n = 1;
    while (n < (int)a.size() || n < (int)b.size()) n <<= 1;
    a.resize(n);
    b.resize(n);
    subset_zeta_transform(a);
    subset_zeta_transform(b);
    for (int i = 0; i < n; ++i) a[i] *= b[i];
    subset_mobius_transform(a);
    return a;
}

#endif

/**
 * @brief OR畳み込み(Bitwise OR Convolution)
 */
