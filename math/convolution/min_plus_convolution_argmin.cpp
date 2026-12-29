#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_ARGMIN_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_MIN_PLUS_CONVOLUTION_ARGMIN_CPP

#include "min_plus_convolution.cpp"

template<class T>
struct MinPlusArgmin {
    vector<T> value;
    vector<int> argmin;
};

template<class T>
inline MinPlusArgmin<T> min_plus_argmin_arbitrary_convex(const vector<T> &a, const vector<T> &b) {
    MinPlusArgmin<T> res;
    res.value = min_plus_detail::convolve<true>(a, b, &res.argmin);
    return res;
}

template<class T>
inline MinPlusArgmin<T> min_plus_argmin_convex_arbitrary(const vector<T> &a, const vector<T> &b) {
    auto res = min_plus_argmin_arbitrary_convex(b, a);
    for (int k = 0; k < (int)res.argmin.size(); ++k) res.argmin[k] = k - res.argmin[k];
    return res;
}

template<class T>
inline MinPlusArgmin<T> min_plus_argmin_convex_convex(const vector<T> &a, const vector<T> &b) {
    MinPlusArgmin<T> res;
    res.value = min_plus_detail::both<true>(a, b, &res.argmin);
    return res;
}

#endif

/**
 * @brief 添字取得付きmin-plus畳み込み
 */
