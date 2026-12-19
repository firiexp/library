#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_SET_POWER_SERIES_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_SET_POWER_SERIES_CPP

#include "subset_convolution.cpp"

template<class T>
vector<T> set_power_series_exp(const vector<T> &f) {
    assert(!f.empty() && (f.size() & (f.size() - 1)) == 0 && f[0] == T(0));
    vector<T> result{T(1)};
    result.reserve(f.size());
    for (size_t len = 1; len < f.size(); len *= 2) {
        vector<T> upper(f.begin() + len, f.begin() + 2 * len);
        auto block = subset_convolution(result, move(upper));
        result.insert(result.end(), block.begin(), block.end());
    }
    return result;
}

template<class T>
vector<T> set_power_series_log(const vector<T> &f) {
    assert(!f.empty() && (f.size() & (f.size() - 1)) == 0 && f[0] == T(1));
    vector<T> result(f.size()), inverse{T(1)};
    for (size_t len = 1; len < f.size(); len *= 2) {
        vector<T> upper(f.begin() + len, f.begin() + 2 * len);
        auto block = subset_convolution(inverse, move(upper));
        copy(block.begin(), block.end(), result.begin() + len);
        if (2 * len < f.size()) {
            auto correction = subset_convolution(inverse, move(block));
            inverse.resize(2 * len);
            for (size_t i = 0; i < len; ++i) inverse[len + i] -= correction[i];
        }
    }
    return result;
}

#endif

/**
 * @brief 集合冪級数の指数と対数
 */
