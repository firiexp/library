#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_SET_POWER_SERIES_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_SET_POWER_SERIES_CPP

#include "subset_convolution.cpp"

namespace set_power_series_detail {
#if FIRIEXP_HAS_X86_SIMD
template<bool Log, unsigned Mod, class T>
vector<T> solve(const vector<T>& f) {
    int n = f.size(), d = 0;
    while ((1 << d) < n) ++d;
    size_t stride = n / 2 + 16;
    vector<unsigned> low((d - 2) * stride), high((d - 1) * stride);
    vector<unsigned char> rank(n / 2);
    for (int s = 1; s < n / 2; ++s) rank[s] = rank[s / 2] + (s & 1);
    vector<T> result(n);
    result[0] = T(!Log);
    auto direct = [&](int s, int rest) {
        result[s] = f[s];
        for (int t = rest; t; t = (t - 1) & rest) {
            if constexpr (Log) result[s] -= f[t] * result[s ^ t];
            else result[s] += result[t] * f[s ^ t];
        }
    };
    for (int len = 1; len < 8; len *= 2) {
        for (int s = len; s < 2 * len; ++s) {
            direct(s, s - len);
            T x = Log ? -f[s] : result[s];
            for (int t = s; t < 8; t = (t + 1) | s) {
                auto& y = low[(rank[s] - 1) * stride + t];
                y = (T::raw(y) + x).val;
            }
        }
    }
    for (int k = 3, len = 8; len < n; ++k, len *= 2) {
        fill_n(high.data(), len, f[len].val);
        for (int j = 1; j < k; ++j) fill_n(high.data() + j * stride, len, 0u);
        for (int s = 1; s < len - 1; ++s) high[rank[s] * stride + s] = f[len + s].val;
        for (int j = 1; j < k; ++j) {
            bitwise_transform_detail::transform_avx2<false>(high.data() + j * stride, len, Mod);
        }
        auto apply = [&] {
            subset_convolution_detail::multiply<Mod, true, Log>(high.data(), low.data(), len, k + 1, stride);
        };
        if constexpr (!Log) apply();
        if (len < n / 2) {
            for (int j = 0; j < k; ++j) {
                unsigned *a = low.data() + j * stride;
                const unsigned *b = high.data() + j * stride;
                for (int s = 0; s < len; ++s) {
                    if constexpr (Log) a[len + s] = (T::raw(a[s]) - T::raw(b[s])).val;
                    else a[len + s] = (T::raw(a[s]) + T::raw(b[s])).val;
                }
            }
        }
        if constexpr (Log) apply();
        for (int j = 1; j < k; ++j) {
            bitwise_transform_detail::transform_avx2<true>(high.data() + j * stride, len, Mod);
        }
        for (int s = 0; s < len - 1; ++s) result[len + s] = T::raw(high[rank[s] * stride + s]);
        int full = 2 * len - 1;
        direct(full, len - 1);
        if (len < n / 4) low[k * stride + full] = (Log ? -f[full] : result[full]).val;
    }
    return result;
}
#endif
}

template<class T>
vector<T> set_power_series_exp(const vector<T> &f) {
    assert(!f.empty() && (f.size() & (f.size() - 1)) == 0 && f[0] == T(0));
#if FIRIEXP_HAS_X86_SIMD
    using bitwise_transform_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod > 0 && mod <= (1U << 31) && sizeof(T) == 4 && is_trivially_copyable_v<T>) {
        if (f.size() >= 128 && FIRIEXP_SIMD_HAS_AVX2()) return set_power_series_detail::solve<false, mod>(f);
    }
#endif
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
#if FIRIEXP_HAS_X86_SIMD
    using bitwise_transform_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod > 0 && mod <= (1U << 31) && sizeof(T) == 4 && is_trivially_copyable_v<T>) {
        if (f.size() >= 128 && FIRIEXP_SIMD_HAS_AVX2()) return set_power_series_detail::solve<true, mod>(f);
    }
#endif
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
