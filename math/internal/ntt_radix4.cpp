#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP

#include "../../util/internal/simd.cpp"

#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

template<unsigned Mod, unsigned PrimitiveRoot>
struct NttTables {
    static_assert(Mod > 2 && Mod < (1U << 31) && (Mod & 1));

    static constexpr int trailing(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctz(x);
#else
        int k = 0;
        while (!(x & 1)) {
            ++k;
            x >>= 1;
        }
        return k;
#endif
    }

    static constexpr int max_base = trailing(Mod - 1);
    unsigned root[31]{}, iroot[31]{}, rate[31]{}, irate[31]{}, inv_pow2[31]{};

    static constexpr unsigned power(unsigned long long x, unsigned k) {
        unsigned long long r = 1;
        while (k) {
            if (k & 1) r = r * x % Mod;
            x = x * x % Mod;
            k >>= 1;
        }
        return r;
    }

    constexpr NttTables() {
        root[max_base] = power(PrimitiveRoot, (Mod - 1) >> max_base);
        iroot[max_base] = power(root[max_base], Mod - 2);
        for (int i = max_base - 1; i >= 0; --i) {
            root[i] = 1ULL * root[i + 1] * root[i + 1] % Mod;
            iroot[i] = 1ULL * iroot[i + 1] * iroot[i + 1] % Mod;
        }
        unsigned long long prod = 1, iprod = 1;
        for (int i = 0; i + 3 <= max_base; ++i) {
            rate[i] = root[i + 3] * prod % Mod;
            irate[i] = iroot[i + 3] * iprod % Mod;
            prod = prod * iroot[i + 3] % Mod;
            iprod = iprod * root[i + 3] % Mod;
        }
        inv_pow2[0] = 1;
        for (int i = 1; i <= 30; ++i) {
            unsigned x = inv_pow2[i - 1];
            inv_pow2[i] = (x + (x & 1) * Mod) / 2;
        }
    }
};

template<unsigned Mod, unsigned PrimitiveRoot>
inline constexpr NttTables<Mod, PrimitiveRoot> ntt_tables{};

#if FIRIEXP_HAS_X86_SIMD
template<unsigned Mod, unsigned PrimitiveRoot>
struct NttRadix4 {
    static_assert(Mod < (1U << 30) && (Mod & 1) && ntt_tables<Mod, PrimitiveRoot>.max_base >= 6);

    static constexpr unsigned inverse() {
        unsigned x = Mod;
        for (int i = 0; i < 5; ++i) x *= 2 - Mod * x;
        return x;
    }

    using V = __m256i;

    __attribute__((target("avx2")))
    static V reduce(V x, unsigned m = 2 * Mod) {
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(m)));
    }

    __attribute__((target("avx2")))
    static V add(V a, V b) {
        return reduce(_mm256_add_epi32(a, b));
    }

    __attribute__((target("avx2")))
    static V sub(V a, V b) {
        return reduce(_mm256_add_epi32(_mm256_sub_epi32(a, b), _mm256_set1_epi32(2 * Mod)));
    }

    template<bool Broadcast>
    __attribute__((target("avx2")))
    static V high(V x, V y) {
        V even = _mm256_mul_epu32(x, y);
        if constexpr (!Broadcast) y = _mm256_srli_epi64(y, 32);
        V odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), y);
        return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
    }

    __attribute__((target("avx2")))
    static V multiply(V x, V y) {
        V mod = _mm256_set1_epi32(Mod);
        V yinv = _mm256_mullo_epi32(y, _mm256_set1_epi32(inverse()));
        V q = _mm256_mullo_epi32(x, yinv);
        return _mm256_sub_epi32(_mm256_add_epi32(high<false>(x, y), mod), high<true>(q, mod));
    }

    struct Constant {
        unsigned value, quotient;

        constexpr Constant(unsigned x = 0) : value(x), quotient((1ULL << 32) * x / Mod) {}
    };

    struct Factor {
        V val, quotient;
    };

    __attribute__((target("avx2")))
    static Factor factor(Constant c) {
        return {_mm256_set1_epi32(c.value), _mm256_set1_epi32(c.quotient)};
    }

    __attribute__((target("avx2")))
    static V multiply(V x, Factor y) {
        V q = high<true>(x, y.quotient);
        return _mm256_sub_epi32(_mm256_mullo_epi32(x, y.val), _mm256_mullo_epi32(q, _mm256_set1_epi32(Mod)));
    }

    template<bool Inverse, class W>
    __attribute__((target("avx2")))
    static void butterfly(V &x, V &y, V &z, V &t, W w1, W w2, W w3, Factor unit) {
        if constexpr (Inverse) {
            V u = add(x, y), v = sub(x, y);
            V w = add(z, t), h = multiply(sub(z, t), unit);
            x = add(u, w);
            y = multiply(add(v, h), w1);
            z = multiply(sub(u, w), w2);
            t = multiply(sub(v, h), w3);
        } else {
            y = multiply(y, w1);
            z = multiply(z, w2);
            t = multiply(t, w3);
            V u = add(x, z), v = sub(x, z);
            V w = add(y, t), h = multiply(sub(y, t), unit);
            x = add(u, w);
            y = sub(u, w);
            z = add(v, h);
            t = sub(v, h);
        }
    }

    __attribute__((target("avx2")))
    static void transpose(V &x, V &y, V &z, V &t) {
        V u = _mm256_unpacklo_epi32(x, y), v = _mm256_unpackhi_epi32(x, y);
        V w = _mm256_unpacklo_epi32(z, t), h = _mm256_unpackhi_epi32(z, t);
        x = _mm256_unpacklo_epi64(u, w);
        y = _mm256_unpackhi_epi64(u, w);
        z = _mm256_unpacklo_epi64(v, h);
        t = _mm256_unpackhi_epi64(v, h);
    }

    struct Rotations {
        static constexpr int levels = NttTables<Mod, PrimitiveRoot>::max_base - 5;
        alignas(32) unsigned first[6][8]{};
        Constant step[levels][6]{};

        constexpr Rotations(const unsigned *rate) {
            for (int row : {0, 3}) {
                int width = row == 0 ? 4 : 1;
                int shift = __builtin_ctz(8 / width);
                unsigned long long rot = 1;
                for (int j = 0; j < 8; ++j) {
                    if (j && j % width == 0) rot = rot * rate[__builtin_ctz(j / width)] % Mod;
                    unsigned long long w = (1ULL << 32) % Mod;
                    for (int t = 0; t < 3; ++t) first[row + t][j] = w = w * rot % Mod;
                }
                for (int j = 0; j < levels; ++j) {
                    unsigned long long r = rot * rate[j + shift] % Mod, w = 1;
                    for (int t = 0; t < 3; ++t) step[j][row + t] = w = w * r % Mod;
                }
            }
        }
    };

    template<bool Inverse, class Mint>
    __attribute__((target("avx2")))
    static void tail(Mint *a, int n, Factor unit) {
        constexpr auto &roots = ntt_tables<Mod, PrimitiveRoot>;
        static constexpr Rotations table(Inverse ? roots.irate : roots.rate);
        V w[6];
        for (int i = 0; i < 6; i++) w[i] = _mm256_load_si256((const V *)table.first[i]);
        for (int s = 0; s < n / 32; ++s, a += 32) {
            V u = _mm256_loadu_si256((const V *)a);
            V v = _mm256_loadu_si256((const V *)(a + 8));
            V g = _mm256_loadu_si256((const V *)(a + 16));
            V h = _mm256_loadu_si256((const V *)(a + 24));
            V x = _mm256_permute2x128_si256(u, g, 0x20);
            V y = _mm256_permute2x128_si256(u, g, 0x31);
            V z = _mm256_permute2x128_si256(v, h, 0x20);
            V t = _mm256_permute2x128_si256(v, h, 0x31);
            if constexpr (!Inverse) butterfly<false>(x, y, z, t, w[0], w[1], w[2], unit);
            transpose(x, y, z, t);
            butterfly<Inverse>(x, y, z, t, w[3], w[4], w[5], unit);
            transpose(x, y, z, t);
            if constexpr (Inverse) butterfly<true>(x, y, z, t, w[0], w[1], w[2], unit);
            else {
                x = reduce(x, Mod);
                y = reduce(y, Mod);
                z = reduce(z, Mod);
                t = reduce(t, Mod);
            }
            _mm256_storeu_si256((V *)a, _mm256_permute2x128_si256(x, y, 0x20));
            _mm256_storeu_si256((V *)(a + 8), _mm256_permute2x128_si256(z, t, 0x20));
            _mm256_storeu_si256((V *)(a + 16), _mm256_permute2x128_si256(x, y, 0x31));
            _mm256_storeu_si256((V *)(a + 24), _mm256_permute2x128_si256(z, t, 0x31));
            if (s + 1 == n / 32) break;
            const auto *step = table.step[__builtin_ctz(~(unsigned)s)];
            for (int i = 0; i < 6; ++i) w[i] = multiply(w[i], factor(step[i]));
        }
    }

    template<bool Inverse, class Mint>
    __attribute__((target("avx2")))
    static void transform(Mint *a, int n, const unsigned *rate, Mint imag) {
        static_assert(sizeof(Mint) == 4);
        Factor unit = factor(imag.val);
        bool odd = __builtin_ctz((unsigned)n) & 1;
        if (odd && !Inverse) radix2(a, n);
        if constexpr (Inverse) tail<true>(a, n, unit);
        int top = n >> (2 + odd);
        for (int p = Inverse ? 16 : top; p >= 16 && p <= top; p = Inverse ? p * 4 : p / 4) {
            Mint rot = 1;
            Mint *b = a;
            for (int s = 0; s < n / (4 * p); ++s, b += 4 * p) {
                Mint r = rot;
                Factor w1 = factor(r.val);
                r *= rot;
                Factor w2 = factor(r.val);
                r *= rot;
                Factor w3 = factor(r.val);
                for (int i = 0; i < p; i += 8) {
                    V x = _mm256_loadu_si256((const V *)(b + i));
                    V y = _mm256_loadu_si256((const V *)(b + i + p));
                    V z = _mm256_loadu_si256((const V *)(b + i + 2 * p));
                    V t = _mm256_loadu_si256((const V *)(b + i + 3 * p));
                    butterfly<Inverse>(x, y, z, t, w1, w2, w3, unit);
                    if (Inverse && p == top) {
                        x = reduce(x, Mod);
                        y = reduce(y, Mod);
                        z = reduce(z, Mod);
                        t = reduce(t, Mod);
                    }
                    _mm256_storeu_si256((V *)(b + i), x);
                    _mm256_storeu_si256((V *)(b + i + p), y);
                    _mm256_storeu_si256((V *)(b + i + 2 * p), z);
                    _mm256_storeu_si256((V *)(b + i + 3 * p), t);
                }
                if (s + 1 < n / (4 * p)) rot *= Mint::raw(rate[__builtin_ctz(~(unsigned)s)]);
            }
        }
        if constexpr (!Inverse) tail<false>(a, n, unit);
        if (odd && Inverse) radix2(a, n);
    }

    template<class Mint>
    __attribute__((target("avx2")))
    static void radix2(Mint *a, int n) {
        for (int i = 0; i < n / 2; i += 8) {
            V x = _mm256_loadu_si256((const V *)(a + i));
            V y = _mm256_loadu_si256((const V *)(a + i + n / 2));
            _mm256_storeu_si256((V *)(a + i), reduce(_mm256_add_epi32(x, y), Mod));
            V z = _mm256_add_epi32(_mm256_sub_epi32(x, y), _mm256_set1_epi32(Mod));
            _mm256_storeu_si256((V *)(a + i + n / 2), reduce(z, Mod));
        }
    }
};
#endif

template<unsigned Mod, unsigned PrimitiveRoot, class Mint>
struct NttPlan {
    static constexpr auto &table = ntt_tables<Mod, PrimitiveRoot>;
    static constexpr int max_base = table.max_base;

    Mint root_pow2(int k) const { return Mint::raw(table.root[k]); }
    Mint iroot_pow2(int k) const { return Mint::raw(table.iroot[k]); }
    Mint inv_size(int n) const { return Mint::raw(table.inv_pow2[table.trailing(n)]); }

    static void radix2(Mint *a, int n) {
        for (int i = 0; i < n / 2; ++i) {
            Mint x = a[i], y = a[i + n / 2];
            a[i] = x + y;
            a[i + n / 2] = x - y;
        }
    }

    template<bool Inverse>
    static void scalar(Mint *a, int n, const unsigned *step, Mint imag) {
        bool odd = table.trailing(n) & 1;
        if (odd && !Inverse) radix2(a, n);
        int top = n >> (2 + odd);
        for (int p = Inverse ? 1 : top; p >= 1 && p <= top; p = Inverse ? p * 4 : p / 4) {
            Mint rot = 1;
            Mint *b = a;
            for (int s = 0; s < n / (4 * p); ++s, b += 4 * p) {
                Mint rot2 = rot * rot, rot3 = rot2 * rot;
                for (int i = 0; i < p; ++i) {
                    using U = unsigned long long;
                    U x = b[i].val, y = b[i + p].val, z = b[i + 2 * p].val, t = b[i + 3 * p].val;
                    if constexpr (Inverse) {
                        U u = x + y, v = x + Mod - y;
                        U w = z + t, h = (z + Mod - t) * imag.val % Mod;
                        b[i] = Mint(u + w);
                        b[i + p] = Mint((v + h) * rot.val);
                        b[i + 2 * p] = Mint((u + 2ULL * Mod - w) * rot2.val);
                        b[i + 3 * p] = Mint((v + Mod - h) * rot3.val);
                    } else {
                        constexpr U m2 = U(Mod) * Mod;
                        y *= rot.val;
                        z *= rot2.val;
                        t *= rot3.val;
                        U u = x + z, v = x + m2 - z;
                        U w = y + t, h = (y + m2 - t) % Mod * imag.val;
                        b[i] = Mint(u + w);
                        b[i + p] = Mint(u + 2 * m2 - w);
                        b[i + 2 * p] = Mint(v + h);
                        b[i + 3 * p] = Mint(v + m2 - h);
                    }
                }
                if (s + 1 < n / (4 * p)) rot *= Mint::raw(step[table.trailing(~(unsigned)s)]);
            }
        }
        if (odd && Inverse) radix2(a, n);
    }

    void transform(vector<Mint> &a, bool inverse) const {
        int n = (int)a.size();
        assert(n > 0 && !(n & (n - 1)) && table.trailing(n) <= max_base);
        if (n <= 1) return;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (Mod < (1U << 30) && max_base >= 6) {
            if (n >= 64 && FIRIEXP_SIMD_HAS_AVX2()) {
                using Fast = NttRadix4<Mod, PrimitiveRoot>;
                if (inverse) Fast::template transform<true>(a.data(), n, table.irate, iroot_pow2(2));
                else Fast::template transform<false>(a.data(), n, table.rate, root_pow2(2));
                return;
            }
        }
#endif
        if (inverse) scalar<true>(a.data(), n, table.irate, iroot_pow2(2));
        else scalar<false>(a.data(), n, table.rate, root_pow2(2));
    }
};

#endif

/**
 * @brief NTT の基数 4 バタフライ
 */
