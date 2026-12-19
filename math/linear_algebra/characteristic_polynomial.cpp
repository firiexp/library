#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_CHARACTERISTIC_POLYNOMIAL_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_CHARACTERISTIC_POLYNOMIAL_CPP

namespace characteristic_polynomial_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }
}

template<class T>
vector<T> characteristic_polynomial(vector<vector<T>> a) {
    using characteristic_polynomial_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    auto subtract = [](vector<T>& dst, const vector<T>& src, T factor, int start) {
        if constexpr (mod) {
            unsigned long long neg = mod - factor.value();
            for (int j = start; j < (int)src.size(); ++j)
                dst[j].value() = (dst[j].value() + neg * src[j].value()) % mod;
        } else {
            for (int j = start; j < (int)src.size(); ++j) dst[j] -= factor * src[j];
        }
    };
    int n = (int)a.size();
    int first = 0;
    auto zero = [](const T& x) { return x == T(0); };
    while (first < n && all_of(a[first].begin() + first + 1, a[first].end(), zero)) ++first;
    vector<pair<int, T>> factors;
    for (int k = first; k + 2 < n; ++k) {
        int pivot = k + 1;
        while (pivot < n && zero(a[pivot][k])) ++pivot;
        if (pivot == n) continue;
        if (pivot != k + 1) {
            swap(a[pivot], a[k + 1]);
            for (auto& row : a) swap(row[pivot], row[k + 1]);
        }
        factors.clear();
        T inv = T(1) / a[k + 1][k];
        for (int i = k + 2; i < n; ++i) {
            if (zero(a[i][k])) continue;
            T factor = a[i][k] * inv;
            a[i][k] = 0;
            subtract(a[i], a[k + 1], factor, k + 1);
            factors.emplace_back(i, factor);
        }
        if (factors.empty()) continue;
        for (int j = first; j < n; ++j) {
            auto& row = a[j];
            if constexpr (mod) {
                __uint128_t sum = row[k + 1].value();
                for (const auto& [i, factor] : factors) sum += 1ULL * factor.value() * row[i].value();
                row[k + 1].value() = sum % mod;
            } else {
                T sum = row[k + 1];
                for (const auto& [i, factor] : factors) sum += factor * row[i];
                row[k + 1] = sum;
            }
        }
    }
    vector<vector<T>> p(n + 1);
    p[0] = {T(1)};
    for (int i = 0; i < n; ++i) {
        p[i + 1].resize(i + 2);
        for (int j = 0; j <= i; ++j) {
            p[i + 1][j + 1] = p[i][j];
            p[i + 1][j] -= a[i][i] * p[i][j];
        }
        T product = 1;
        for (int k = i - 1; k >= first; --k) {
            if (zero(a[k + 1][k])) break;
            product *= a[k + 1][k];
            if (zero(a[k][i])) continue;
            T factor = product * a[k][i];
            subtract(p[i + 1], p[k], factor, 0);
        }
    }
    return p[n];
}

/**
 * @brief 特性多項式
 */

#endif
