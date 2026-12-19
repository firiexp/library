#ifndef FIRIEXP_LIBRARY_MATH_CONVOLUTION_SUBSET_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_MATH_CONVOLUTION_SUBSET_CONVOLUTION_CPP

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

namespace subset_convolution_detail {
template<class T>
constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }

constexpr int batch_size(unsigned mod) {
    constexpr unsigned long long max_terms = numeric_limits<unsigned>::digits;
    const unsigned long long x = mod - 1;
    return mod == 1 ? max_terms : min(max_terms, (~0ULL - x) / (x * x));
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<bool Inverse>
__attribute__((target("avx2"))) inline __m256i combine(__m256i x, __m256i y, __m256i m) {
    auto z = Inverse ? _mm256_sub_epi32(x, y) : _mm256_add_epi32(x, y);
    auto alt = Inverse ? _mm256_add_epi32(z, m) : _mm256_sub_epi32(z, m);
    return _mm256_min_epu32(z, alt);
}

template<bool Inverse>
__attribute__((target("avx2"))) void transform(unsigned *a, int n, unsigned mod) {
    const __m256i m = _mm256_set1_epi32(mod);
    for (int end = 8; end <= n; end += 8) {
        auto p = (__m256i *)(a + end - 8);
        auto x = _mm256_loadu_si256(p);
        x = combine<Inverse>(x, _mm256_slli_epi64(x, 32), m);
        x = combine<Inverse>(x, _mm256_slli_si256(x, 8), m);
        x = combine<Inverse>(x, _mm256_permute2x128_si256(x, x, 0x08), m);
        _mm256_storeu_si256(p, x);
        for (int step = 8; step < (end & -end); step *= 2) {
            for (int i = end - step; i < end; i += 8) {
                auto dst = (__m256i *)(a + i);
                auto src = (const __m256i *)(a + i - step);
                auto z = combine<Inverse>(_mm256_loadu_si256(dst), _mm256_loadu_si256(src), m);
                _mm256_storeu_si256(dst, z);
            }
        }
    }
}

template<unsigned Mod>
__attribute__((target("avx2"))) void multiply(unsigned *a, const unsigned *b, int n, int lg) {
    constexpr int batch = batch_size(Mod);
    constexpr int block = 512;
    size_t stride = n + 16;
    for (int start = 0; start < n; start += block) {
        for (int k = lg - 1; k >= 2; --k) {
            for (int first = 1; first < k; first += batch) {
                int end = min(k, first + batch);
                for (int s = start; s < min(n, start + block); s += 8) {
                    unsigned *dst = a + (k - 1) * stride + s;
                    auto even = _mm256_setzero_si256(), odd = even;
                    if (first > 1) {
                        auto prev = _mm256_loadu_si256((const __m256i *)dst);
                        even = _mm256_blend_epi32(prev, even, 0xaa);
                        odd = _mm256_srli_epi64(prev, 32);
                    }
                    for (int i = first; i < end; ++i) {
                        auto x = _mm256_loadu_si256((const __m256i *)(a + (i - 1) * stride + s));
                        auto y = _mm256_loadu_si256((const __m256i *)(b + (k - i - 1) * stride + s));
                        even = _mm256_add_epi64(even, _mm256_mul_epu32(x, y));
                        odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
                    }
                    unsigned long long u[4], v[4];
                    _mm256_storeu_si256((__m256i *)u, even);
                    _mm256_storeu_si256((__m256i *)v, odd);
                    for (int j = 0; j < 4; ++j) {
                        dst[2 * j] = u[j] % Mod;
                        dst[2 * j + 1] = v[j] % Mod;
                    }
                }
            }
        }
    }
}

template<unsigned Mod, class T>
vector<T> convolution(const vector<T> &a, const vector<T> &b, int lg) {
    int n = a.size();
    size_t stride = n + 16;
    vector<unsigned> fa(stride * (lg - 1)), fb(fa.size());
    for (int s = 1; s < n - 1; ++s) {
        size_t i = (__builtin_popcount(s) - 1) * stride + s;
        fa[i] = a[s].val;
        fb[i] = b[s].val;
    }
    for (int i = 0; i < lg - 1; ++i) {
        transform<false>(fa.data() + i * stride, n, Mod);
        transform<false>(fb.data() + i * stride, n, Mod);
    }
    multiply<Mod>(fa.data(), fb.data(), n, lg);
    for (int i = 1; i < lg - 1; ++i) transform<true>(fa.data() + i * stride, n, Mod);
    vector<T> c(n);
    c[0] = a[0] * b[0];
    for (int s = 1; s < n - 1; ++s) {
        int rank = __builtin_popcount(s);
        c[s] = a[0] * b[s];
        c[s] += a[s] * b[0];
        if (rank >= 2) c[s] += T::raw(fa[(rank - 1) * stride + s]);
    }
    for (int s = 0; s < n; ++s) c.back() += a[s] * b[n - 1 - s];
    return c;
}
#endif
}

template<class T>
vector<T> subset_convolution(vector<T> a, vector<T> b){
    using subset_convolution_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    constexpr bool fixed_mod = mod > 0 && mod <= (1U << 31);
    int n = 1;
    while (n < (int)a.size() || n < (int)b.size()) n <<= 1;
    a.resize(n);
    b.resize(n);
    int lg = 0;
    while ((1 << lg) < n) ++lg;
    if constexpr (fixed_mod) {
        if (lg <= 6) {
            vector<T> c(n);
            for (int s = 0; s < n; ++s) {
                for (int t = s;; t = (t - 1) & s) {
                    c[s] += a[t] * b[s ^ t];
                    if (!t) break;
                }
            }
            return c;
        }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (__builtin_cpu_supports("avx2")) {
            return subset_convolution_detail::convolution<mod>(a, b, lg);
        }
#endif
    }
    int w = lg + 1;
    vector<int> pc(n);
    for (int s = 1; s < n; ++s) pc[s] = pc[s >> 1] + (s & 1);
    vector<int> lim2(w);
    for (int k = 0; k < w; ++k) lim2[k] = min(lg, k << 1);

    vector<T> fa(n * w), fb(n * w);
    for (int s = 0; s < n; ++s) {
        int base = s * w;
        fa[base + pc[s]] = a[s];
        fb[base + pc[s]] = b[s];
    }

    auto for_each_block = [&](auto visit) {
        for (int end = 2; end <= n; end += 2) {
            for (int step = 1; step < (end & -end); step *= 2) {
                visit(end - 2 * step, step);
            }
        }
    };
    for_each_block([&](int block, int step) {
        int lower = pc[block];
        for (int j = 0; j < step; ++j) {
            int s = block + j;
            int t = s + step;
            T *as = fa.data() + s * w;
            T *at = fa.data() + t * w;
            T *bs = fb.data() + s * w;
            T *bt = fb.data() + t * w;
            for (int k = lower, lim = pc[s]; k <= lim; ++k) {
                at[k] += as[k];
                bt[k] += bs[k];
            }
        }
    });
    for (int s = 0; s < n; ++s) {
        T *as = fa.data() + s * w;
        const T *bs = fb.data() + s * w;
        int p = pc[s];
        int lim = lim2[p];
        for (int k = lim; k >= p; --k) {
            int l = k - p, r = p;
            if constexpr (fixed_mod) {
                constexpr int batch = subset_convolution_detail::batch_size(mod);
                unsigned long long sum = 0;
                for (int first = l; first <= r; first += batch) {
                    for (int i = first, end = min(r + 1, first + batch); i < end; ++i) {
                        sum += 1ULL * as[i].val * bs[k - i].val;
                    }
                    sum %= mod;
                }
                as[k] = T::raw(sum);
            } else {
                T sum = 0;
                for (int i = l; i <= r; ++i) sum += as[i] * bs[k - i];
                as[k] = sum;
            }
        }
    }
    for_each_block([&](int block, int step) {
        for (int j = 0; j < step; ++j) {
            int s = block + j;
            int t = s + step;
            T *cs = fa.data() + s * w;
            T *ct = fa.data() + t * w;
            for (int k = pc[t], lim = lim2[pc[s]]; k <= lim; ++k) {
                ct[k] -= cs[k];
            }
        }
    });

    vector<T> c(n);
    for (int s = 0; s < n; ++s) {
        c[s] = fa[s * w + pc[s]];
    }
    return c;
}

#endif

/**
 * @brief 部分集合畳み込み(Subset Convolution)
 */
