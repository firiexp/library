#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_CPP

template<class T>
using SparseMatrix = vector<vector<pair<int, T>>>;

namespace wiedemann_detail {
template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

template<class T, class Terms>
inline T dot(size_t n, Terms terms) {
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    if constexpr (mod && mod <= (1U << 31)) {
        constexpr int batch = mod <= (1U << 30) ? 16 : 4;
        unsigned long long sum = 0;
        for (size_t i = 0; i < n;) {
            size_t end = min(n, i + batch);
            for (; i < end; ++i) {
                auto [x, y] = terms(i);
                sum += 1ULL * x.val * y.val;
            }
            sum %= mod;
        }
        return T::raw(sum);
    } else {
        T sum(0);
        for (size_t i = 0; i < n; ++i) {
            auto [x, y] = terms(i);
            sum += x * y;
        }
        return sum;
    }
}
}

#endif

/**
 * @brief 疎行列の行リスト表現
 */
