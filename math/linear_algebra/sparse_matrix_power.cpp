#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_POWER_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_SPARSE_MATRIX_POWER_CPP

#include "sparse_matrix.cpp"
#include "../../fps/recurrence/berlekamp_massey.cpp"
#include "../../fps/internal/poly.cpp"
#include "../../fps/recurrence/fastkitamasa.cpp"

namespace wiedemann_detail {
inline constexpr unsigned long long max_product_term = 1ULL * (ntt_mod - 1) * (ntt_mod - 1);
inline constexpr size_t row_batch = min<unsigned long long>(16ULL, ~0ULL / max_product_term);
inline constexpr int step_batch = min<unsigned long long>(16ULL, (~0ULL - (ntt_mod - 1)) / max_product_term);

inline mint row_product(const vector<pair<int, mint>> &row, const vector<mint> &v) {
    if (row.size() <= row_batch) {
        unsigned long long sum = 0;
        for (auto [i, x] : row) sum += 1ULL * x.val * v[i].val;
        return mint::raw(sum % ntt_mod);
    }
    return dot<mint>(row.size(), [&](size_t i) { return pair{row[i].second, v[row[i].first]}; });
}

inline void apply_step(const SparseMatrix<mint> &a, vector<mint> &v, vector<mint> &next) {
    for (int i = 0; i < (int)a.size(); ++i) next[i] = row_product(a[i], v);
    v.swap(next);
}

template<class Candidate>
inline optional<vector<mint>> checked_power(const SparseMatrix<mint> &a, long long k,
        const vector<mint> &v, Candidate candidate) {
    int n = a.size();
    for (int trial = 0; trial < 8; ++trial) {
        poly f(candidate());
        int d = f.size() - 1;
        if (d <= 0) continue;
        poly r = FastKitamasa(f).kitamasa(k);
        vector<mint> power = v, next(n);
        vector<unsigned long long> result(n), check(n);
        for (int t = 0; t < d; ++t) {
            unsigned long long x = r[t].val, y = f[t].val;
            for (int i = 0; i < n; ++i) {
                result[i] += x * power[i].val;
                check[i] += y * power[i].val;
            }
            if ((t + 1) % step_batch == 0) for (int i = 0; i < n; ++i) {
                result[i] %= ntt_mod;
                check[i] %= ntt_mod;
            }
            apply_step(a, power, next);
        }
        bool valid = true;
        for (int i = 0; i < n; ++i) {
            if (mint::raw(check[i] % ntt_mod) + f[d] * power[i] != mint(0)) valid = false;
            next[i] = mint::raw(result[i] % ntt_mod);
        }
        if (valid) return next;
    }
    return nullopt;
}
}

inline optional<vector<mint>> sparse_matrix_pow_apply(const SparseMatrix<mint> &a, long long k,
        const vector<mint> &v, uint64_t seed = random_device{}()) {
    assert(a.size() == v.size() && a.size() <= (1 << (NTT::max_base - 1)) && k >= 0);
    if (k == 0 || all_of(v.begin(), v.end(), [](mint x) { return x == 0; })) return v;
    int n = a.size();
    if (k <= 2 * n) {
        vector<mint> x = v, y(n);
        for (int i = 0; i < k; ++i) wiedemann_detail::apply_step(a, x, y);
        return x;
    }
    mt19937_64 rng(seed);
    bool short_trial = true;
    return wiedemann_detail::checked_power(a, k, v, [&] {
        vector<mint> u(n), x = v, y(n), series;
        series.reserve(2 * n);
        uniform_int_distribution<unsigned> sample(0, ntt_mod - 1);
        for (auto &z : u) z = sample(rng);
        int span = short_trial && n > 256 ? 64 : n;
        short_trial = false;
        for (;;) {
            for (int i = (int)series.size(); i < 2 * span; ++i) {
                if (i) wiedemann_detail::apply_step(a, x, y);
                series.push_back(wiedemann_detail::dot<mint>(n, [&](int j) { return pair{u[j], x[j]}; }));
            }
            auto f = berlekamp_massey(series);
            if (span == n || (!f.empty() && (int)f.size() < span)) {
                reverse(f.begin(), f.end());
                for (auto &z : f) z = -z;
                f.push_back(1);
                return f;
            }
            span = n;
        }
    });
}

#endif

/**
 * @brief 疎行列の累乗と列ベクトルの積
 */
