#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_MOD_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_MATRIX_DETERMINANT_MOD_CPP

#include "../integer/extgcd.cpp"
#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>

namespace determinant_mod_detail {
__attribute__((target("avx2")))
inline void update(ll *row, const ll *pivot, int n, ll q) {
    auto factor = _mm256_set1_epi64x(q);
    int i = 0;
    for (; n - i >= 4; i += 4) {
        auto y = _mm256_loadu_si256((const __m256i*)(row + i));
        auto x = _mm256_loadu_si256((const __m256i*)(pivot + i));
        y = _mm256_add_epi64(y, _mm256_mul_epu32(factor, x));
        _mm256_storeu_si256((__m256i*)(row + i), y);
    }
    for (; i < n; ++i) row[i] += q * pivot[i];
}
}
#endif

inline ll matrix_determinant_mod(vector<vector<ll>> a, int mod) {
    assert(mod >= 1 && a.size() <= size_t(numeric_limits<int>::max()));
    for ([[maybe_unused]] const auto &row : a) assert(row.size() == a.size());
    if (mod == 1) return 0;
    int n = int(a.size());
    for (auto &row : a) {
        for (ll &x : row) {
            if (0 <= x && x < mod) continue;
            x %= mod;
            if (x < 0) x += mod;
        }
    }

#ifdef __SIZEOF_INT128__
    unsigned long long inv = ~0ULL / mod;
#endif
    auto reduce = [&](ll x) -> ll {
#ifdef __SIZEOF_INT128__
        ll q = (static_cast<unsigned __int128>(x) * inv) >> 64;
        ll r = x - q * mod;
        return r >= mod ? r - mod : r;
#else
        return x % mod;
#endif
    };
    ll bound = mod - 1;
    ll batch = (numeric_limits<ll>::max() - bound) / (bound * bound);
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    bool avx2 = FIRIEXP_SIMD_HAS_AVX2();
#endif
    ll det = 1;
    vector<pair<int, ll>> state(n, {0, batch});
    for (int i = 0; i < n; ++i) {
        int t = i;
        for (; t < n; ++t) {
            auto &row = a[t];
            auto &[first, left] = state[t];
            for (int j = first; j < i; ++j) {
                ll x = reduce(row[j]);
                if (!x) continue;
                auto &pivot = a[j];
                ll p = pivot[j];
                if (p == 1 || x % p == 0) {
                    if (!left) {
                        for (int k = j + 1; k < n; ++k) row[k] = reduce(row[k]);
                        left = batch;
                    }
                    --left;
                    ll q = mod - (p == 1 ? x : x / p);
#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
                    if (avx2 && n - j > 16) {
                        determinant_mod_detail::update(row.data() + j + 1, pivot.data() + j + 1, n - j - 1, q);
                        continue;
                    }
#endif
                    for (int k = j + 1; k < n; ++k) row[k] += q * pivot[k];
                } else {
                    ll u, v, g = extgcd(p, x, u, v);
                    if (u < 0) u += mod;
                    if (v < 0) v += mod;
                    ll b = mod - x / g, c = p / g;
                    pivot[j] = g;
                    for (int k = j + 1; k < n; ++k) {
                        ll z = pivot[k], y = reduce(row[k]);
                        pivot[k] = reduce(u * z + v * y);
                        row[k] = reduce(b * z + c * y);
                    }
                    left = batch;
                }
            }
            row[i] = reduce(row[i]);
            if (row[i]) {
                if (left != batch)
                    for (int j = i + 1; j < n; ++j) row[j] = reduce(row[j]);
                if (i != t) {
                    swap(a[i], row);
                    state[t] = state[i];
                    det = -det;
                }
                break;
            }
            first = i + 1;
        }
        if (t == n) return 0;
    }
    for (int i = 0; i < n; ++i) det = det * a[i][i] % mod;
    return det < 0 ? det + mod : det;
}

template<class Mint>
inline Mint matrix_determinant_mod(const vector<vector<Mint>> &a) {
    auto mod = Mint::get_mod();
    assert(1 <= mod && mod <= INT_MAX);
    assert(a.size() <= size_t(numeric_limits<int>::max()));
    int n = int(a.size());
    vector<vector<ll>> values(n, vector<ll>(n));
    for (int i = 0; i < n; ++i) {
        assert(a[i].size() == a.size());
        for (int j = 0; j < n; ++j) values[i][j] = a[i][j].value();
    }
    return Mint(matrix_determinant_mod(std::move(values), (int)mod));
}

#endif

/**
 * @brief 任意 mod の行列式
 */
