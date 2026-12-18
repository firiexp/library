#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_POWER_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_POWER_CPP

#include "sparse_matrix_determinant.cpp"
#include "../../fps/core/ntt.cpp"
#include "../../fps/recurrence/fastkitamasa.cpp"

namespace wiedemann_detail {
template<class Candidate>
optional<vector<mint>> checked_power(const SparseMatrix<mint>& a, long long k,
                                     const vector<mint>& v, Candidate candidate) {
    int n = a.size();
    for (int trial = 0; trial < 8; ++trial) {
        poly f(candidate());
        int d = f.size() - 1;
        if (d == 0) continue;
        poly r = FastKitamasa(f).kitamasa(k);
        vector<mint> power = v, next(n), result(n), check(n);
        for (int t = 0; t < d; ++t) {
            for (int i = 0; i < n; ++i) {
                result[i] += r[t] * power[i];
                check[i] += f[t] * power[i];
                mint sum = 0;
                for (auto [j, value] : a[i]) sum += value * power[j];
                next[i] = sum;
            }
            power.swap(next);
        }
        bool valid = true;
        for (int i = 0; i < n; ++i) {
            if (check[i] + f[d] * power[i] != mint(0)) valid = false;
        }
        if (valid) return result;
    }
    return nullopt;
}
}

optional<vector<mint>> sparse_matrix_pow_apply(const SparseMatrix<mint>& a, long long k,
                                                const vector<mint>& v, uint64_t seed = random_device{}()) {
    assert(a.size() == v.size() && a.size() <= (1 << 22) && k >= 0);
    if (k == 0 || all_of(v.begin(), v.end(), [](mint x) { return x == 0; })) return v;
    mt19937_64 rng(seed);
    return wiedemann_detail::checked_power(a, k, v, [&] {
        return wiedemann_detail::projected_polynomial(a, {}, rng);
    });
}

#endif

/**
 * @brief 疎行列の累乗と列ベクトルの積
 */
