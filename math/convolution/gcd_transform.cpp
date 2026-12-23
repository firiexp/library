#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_GCD_TRANSFORM_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_GCD_TRANSFORM_CPP

#include "../prime/get_prime.cpp"
#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace gcd_transform_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

#if FIRIEXP_HAS_X86_SIMD
template<bool Inverse, class T>
__attribute__((target("avx2"))) void apply_prime_avx2(T *v, int p, int limit, unsigned mod) {
    const auto m = _mm256_set1_epi32(mod);
    const auto d = _mm256_setr_epi32(0, p, 2 * p, 3 * p, 4 * p, 5 * p, 6 * p, 7 * p);
    int rem = 8 + limit % 8;
    if constexpr (Inverse) {
        for (int j = 1; j <= rem; ++j) v[j] -= v[j * p];
    }
    for (int i = 0; i < limit - rem; i += 8) {
        int j = Inverse ? rem + i + 1 : limit - i - 7;
        auto *dst = (__m256i *)(v + j);
        auto x = _mm256_loadu_si256(dst);
        auto y = _mm256_i32gather_epi32((const int *)(v + j * p), d, 4);
        auto z = Inverse ? _mm256_sub_epi32(x, y) : _mm256_add_epi32(x, y);
        auto alt = Inverse ? _mm256_add_epi32(z, m) : _mm256_sub_epi32(z, m);
        _mm256_storeu_si256(dst, _mm256_min_epu32(z, alt));
    }
    if constexpr (!Inverse) {
        for (int j = rem; j; --j) v[j] += v[j * p];
    }
}
#endif

template<bool Inverse, class T>
void transform(vector<T>& v, const vector<int>& primes, int r) {
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    auto first = primes.begin();
    for (; first != primes.end(); ++first) {
        int p = *first;
        int limit = r / p;
        if (p > limit) break;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (mod > 0 && mod <= (1U << 31) && sizeof(T) == 4 && is_trivially_copyable_v<T>) {
            if (limit >= 64 && FIRIEXP_SIMD_HAS_AVX2()) {
                apply_prime_avx2<Inverse>(v.data(), p, limit, mod);
                continue;
            }
        }
#endif
        if constexpr (Inverse) {
            for (int j = 1; j <= limit; ++j) v[j] -= v[j * p];
        } else {
            for (int j = limit; j != 0; --j) v[j] += v[j * p];
        }
    }
    if (first == primes.end() || *first > r) return;
    int blocks = min(128, r / (1 << 20) + 1);
    int lo = 0;
    for (int block = 1; block <= blocks; ++block) {
        int hi = int(1LL * block * r / blocks);
        int limit = hi / *first;
        auto last = primes.end();
        for (int j = 1; j <= limit; ++j) {
            last = upper_bound(first, last, hi / j);
            auto left = lo ? upper_bound(first, last, lo / j) : first;
            if constexpr (mod > 0 && mod <= (1U << 31)) {
                unsigned long long sum = 0;
                for (auto it = left; it != last; ++it) sum += v[j * (*it)].val;
                if constexpr (Inverse) v[j] -= T(sum);
                else v[j] += T(sum);
            } else {
                for (auto it = left; it != last; ++it) {
                    if constexpr (Inverse) v[j] -= v[j * (*it)];
                    else v[j] += v[j * (*it)];
                }
            }
        }
        lo = hi;
    }
}
}

template<class T>
void gcd_transform(vector<T>& v) {
    if (v.size() <= 2) return;
    int r = (int)v.size() - 1;
    gcd_transform_detail::transform<false>(v, get_prime(r), r);
}

template<class T>
void gcd_itransform(vector<T>& v) {
    if (v.size() <= 2) return;
    int r = (int)v.size() - 1;
    gcd_transform_detail::transform<true>(v, get_prime(r), r);
}

template<class T>
vector<T> gcd_convolution(vector<T> a, vector<T> b) {
    int n = max(a.size(), b.size());
    if (a.size() <= 1 || b.size() <= 1) return vector<T>(n);
    int m = min(a.size(), b.size());
    auto primes = get_prime(n - 1);
    gcd_transform_detail::transform<false>(a, primes, (int)a.size() - 1);
    gcd_transform_detail::transform<false>(b, primes, (int)b.size() - 1);
    for (int i = 1; i < m; ++i) a[i] *= b[i];
    gcd_transform_detail::transform<true>(a, primes, m - 1);
    if (a.size() < b.size()) {
        move(a.begin() + 1, a.end(), b.begin() + 1);
        a.swap(b);
    }
    a[0] = T(0);
    fill(a.begin() + m, a.end(), T(0));
    return a;
}

#endif

/**
 * @brief 倍数の総和変換とGCD畳み込み
 */
