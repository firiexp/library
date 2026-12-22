#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_AND_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_AND_CONVOLUTION_CPP

#include "../internal/bitwise_transform.cpp"

template<class T>
void superset_zeta_transform(vector<T> &v) {
    bitwise_transform_detail::transform<false, true>(v);
}

template<class T>
void superset_mobius_transform(vector<T> &v) {
    bitwise_transform_detail::transform<true, true>(v);
}

template<class T>
vector<T> and_convolution(vector<T> a, vector<T> b) {
    int n = 1;
    while (n < (int)a.size() || n < (int)b.size()) n <<= 1;
    a.resize(n);
    b.resize(n);
    superset_zeta_transform(a);
    superset_zeta_transform(b);
    for (int i = 0; i < n; ++i) a[i] *= b[i];
    superset_mobius_transform(a);
    return a;
}

#endif

/**
 * @brief AND畳み込み(Bitwise AND Convolution)
 */
