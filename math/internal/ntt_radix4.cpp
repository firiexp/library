#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP
#define FIRIEXP_LIBRARY_MATH_INTERNAL_NTT_RADIX4_CPP

#include "../../util/internal/simd.cpp"

template<int W> struct NttWord;
template<> struct NttWord<1> { using V = unsigned long long; };

#if FIRIEXP_HAS_X86_SIMD && (defined(__clang__) || (defined(__GNUC__) && __GNUC__ >= 12))
#define FIRIEXP_NTT_SIMD 1
#include <immintrin.h>
#define FIRIEXP_NTT_FN __attribute__((always_inline)) inline

template<int W>
struct NttWord {
    typedef unsigned V __attribute__((vector_size(4 * W), aligned(1), may_alias));
    typedef unsigned long long A __attribute__((vector_size(32)));
    typedef unsigned long long B __attribute__((vector_size(64)));
    using D = conditional_t<W == 8, A, B>;

    [[gnu::target("avx2")]] static void mul(A &z, const A &x, const A &y) {
        z = A(_mm256_mul_epu32(__m256i(x), __m256i(y)));
    }
    [[gnu::target("avx512f")]] static void mul(B &z, const B &x, const B &y) {
        z = B(_mm512_maskz_mul_epu32(255, __m512i(x), __m512i(y)));
    }
    [[gnu::target("avx2")]] static void cap(V &a, const V &b) {
        a = V(_mm256_min_epu32(__m256i(a), __m256i(b)));
    }
    [[gnu::target("avx2")]] static void blend(V &z, const D &a, const D &b) {
        z = V(_mm256_blend_epi32(_mm256_srli_epi64(__m256i(a), 32), __m256i(b), 0xaa));
    }
};
#else
#define FIRIEXP_NTT_SIMD 0
#define FIRIEXP_NTT_FN inline
#endif

template<unsigned M, unsigned G, class Mint>
struct NttPlan {
    static_assert(M > 2 && M < (1U << 31) && (M & 1));
    using U = unsigned long long;

    static constexpr int ctz(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctz(x);
#else
        return x & 1 ? 0 : 1 + ctz(x >> 1);
#endif
    }

    static constexpr int max_base = ctz(M - 1);
    struct Roots {
        unsigned root[31]{}, rate[31]{};
        static constexpr int trailing(unsigned x) { return ctz(x); }
        static constexpr unsigned power(U a, unsigned k) {
            U r = 1;
            for (; k; k >>= 1, a = a * a % M)
                if (k & 1) r = r * a % M;
            return r;
        }
        constexpr Roots(bool inv) {
            unsigned t = (M - 1) >> max_base;
            U r = power(G, inv ? M - 1 - t : t);
            for (int i = max_base; i >= 0; --i, r = r * r % M) root[i] = r;
            for (int i = 3; i <= max_base; ++i)
                rate[i - 3] = U(root[i]) * root[i - 1] % M * (M - root[2]) % M;
        }
    };
    static constexpr Roots table{false}, backward{true};

    static constexpr unsigned inverse() {
        unsigned r = M;
        for (int i = 0; i < 5; ++i) r *= 2 - r * M;
        return r;
    }

    Mint root_pow2(int k) const { return Mint::raw(table.root[k]); }
    Mint iroot_pow2(int k) const { return Mint::raw(backward.root[k]); }
    Mint inv_size(int n) const {
        int h = ctz(n);
        return Mint::raw((U(-inverse() & ((1U << h) - 1)) * M + 1) >> h);
    }

    struct Factor {
        unsigned v, q;
        constexpr Factor(unsigned x = 0) : v(x), q((U(x) << 32) / M) {}
    };

private:
    template<int W, bool Inv> struct Kernel;

#if FIRIEXP_NTT_SIMD
    template<class T, unsigned T::* = &T::val>
    static constexpr bool packed(int) { return sizeof(T) == 4; }
    template<class> static constexpr bool packed(...) { return false; }

    template<bool I>
    [[gnu::target("avx2")]] static void simd8(Mint *p, int n) { Kernel<8, I>::run(p, n); }

    template<bool I>
    [[gnu::target("avx512f")]] static void simd16(Mint *p, int n) { Kernel<16, I>::run(p, n); }
#endif

    template<bool I>
    static void run(Mint *p, int n) {
#if FIRIEXP_NTT_SIMD
        if constexpr (M < (1U << 30) && max_base >= 6 && packed<Mint>(0)) {
            if (n >= 64 && FIRIEXP_SIMD_HAS_AVX512F()) return simd16<I>(p, n);
            if (n >= 64 && FIRIEXP_SIMD_HAS_AVX2()) return simd8<I>(p, n);
        }
#endif
        Kernel<1, I>::run(p, n);
    }

public:
    void transform(vector<Mint> &a, bool inverse) const {
        int n = int(a.size());
        assert(n > 0 && !(n & (n - 1)) && ctz(n) <= max_base);
        if (n <= 1) return;
        if (inverse) run<true>(a.data(), n);
        else run<false>(a.data(), n);
    }
};

template<unsigned M, unsigned G, class Mint>
template<int W, bool Inv>
struct NttPlan<M, G, Mint>::Kernel {
    using Word = NttWord<W>;
    using V = typename Word::V;
    static constexpr const Roots &roots = Inv ? backward : table;
    static constexpr conditional_t<W == 1, U, unsigned> bias =
        W > 1 ? 2 * M : Inv ? M : U(M) * M;

    static unsigned reduce(U x) {
#if defined(__SIZEOF_INT128__) && (defined(__GNUC__) || defined(__clang__))
        using Wide = unsigned __int128;
        constexpr int h = 64 + 31 - __builtin_clz(M);
        constexpr Wide one = Wide(1) << h;
        constexpr bool down = Wide(4) * M * M * (M - one % M) > one;
        constexpr U inv = one / M + !down;
        return unsigned(x) - unsigned(Wide(x + down) * inv >> h) * M;
#else
        return x % M;
#endif
    }

    struct X {
        V v;
        FIRIEXP_NTT_FN X cut(unsigned m = 2 * M) const {
            if constexpr (W == 1) return *this;
            else if constexpr (W == 16) return {v < v - m ? v : v - m};
            else {
                X x{v};
                Word::cap(x.v, v - m);
                return x;
            }
        }
        FIRIEXP_NTT_FN X operator+(const X &b) const { return {v + b.v}; }
        FIRIEXP_NTT_FN X operator-(const X &b) const { return {v + bias - b.v}; }

        FIRIEXP_NTT_FN X diff(const X &b) const { return {v + (W == 1 ? 2 * bias : bias) - b.v}; }

        FIRIEXP_NTT_FN X high(const V &y, bool same) const {
            using D = typename Word::D;
            D a, b;
            Word::mul(a, D(v), D(y));
            Word::mul(b, D(v) >> 32, same ? D(y) : D(y) >> 32);
            X z;
            if constexpr (W == 8) Word::blend(z.v, a, b);
            else z.v = V((a >> 32) | (b & 0xffffffff00000000ULL));
            return z;
        }
        FIRIEXP_NTT_FN X operator*(Factor b) const {
            if constexpr (W == 1) return {v * b.v};
            else return {v * b.v - high(V{} + b.q, true).v * M};
        }
        FIRIEXP_NTT_FN X imag() const {
            constexpr U i = roots.root[2];
            if constexpr (W == 1) return {Inv ? reduce(v * i) : U(reduce(v)) * i};
            else return *this * Factor(i);
        }
        FIRIEXP_NTT_FN X operator*(const X &b) const {
            X q{v * b.v * inverse()};
            return {high(b.v, false).v + M - q.high(V{} + M, true).v};
        }
    };

    template<class T>
    static FIRIEXP_NTT_FN void apply(X &x, X &y, X &z, X &t, const T &a, const T &b, const T &c) {
        if constexpr (Inv) {
            X u = (x + y).cut(), v = (x - y).cut(), w = (z + t).cut(), h = (z - t).imag();
            x = (u + w).cut(); y = (v + h) * a; z = u.diff(w) * b; t = (v - h) * c;
        } else {
            x = x.cut();
            y = y * a; z = z * b; t = t * c;
            X u = (x + z).cut(), v = (x - z).cut(), w = (y + t).cut(), h = (y - t).imag();
            x = u + w; y = u.diff(w); z = v + h; t = v - h;
        }
    }

    static FIRIEXP_NTT_FN X read(Mint *p) {
        if constexpr (W == 1) return {U(p->val)};
        else return {*(const V *)p};
    }
    static FIRIEXP_NTT_FN void write(Mint *p, const X &x, bool last) {
        if constexpr (W == 1) *p = Mint::raw(reduce(x.v));
        else *(V *)p = last ? x.cut().cut(M).v : x.v;
    }

#if FIRIEXP_NTT_SIMD
    struct Rotations {
        unsigned first[6][W]{};
        Factor step[max_base][6]{};
        constexpr Rotations() {
            for (int i : {0, 3}) {
                int d = i ? 1 : 4;
                U r = 1;
                for (int j = 0; j < W; ++j) {
                    if (j && j % d == 0) r = r * roots.rate[ctz(j / d)] % M;
                    U f = (1ULL << 32) % M;
                    for (int k = i; k < i + 3; ++k) first[k][j] = f = f * r % M;
                }
                for (int j = 0; j < max_base - 5; ++j) {
                    U a = r * roots.rate[j + ctz(W / d)] % M, f = 1;
                    for (int k = i; k < i + 3; ++k) step[j][k] = f = f * a % M;
                }
            }
        }
    };

    template<int P, int... I>
    static FIRIEXP_NTT_FN void flip(X &x, X &y, integer_sequence<int, I...>) {
        V a = x.v, b = y.v;
        x.v = __builtin_shufflevector(a, b, ((I & ~P) + (I & P ? W : 0))...);
        y.v = __builtin_shufflevector(a, b, ((I | P) + (I & P ? W : 0))...);
    }
    template<int P>
    static FIRIEXP_NTT_FN void transpose(X &x, X &y, X &z, X &t) {
        make_integer_sequence<int, W> lanes;
        flip<P>(x, y, lanes); flip<P>(z, t, lanes);
        if constexpr (2 * P < W) {
            flip<2 * P>(x, z, lanes);
            flip<2 * P>(y, t, lanes);
        }
    }

    static FIRIEXP_NTT_FN void tail(Mint *a, int n, int base, X *w) {
        static constexpr Rotations rotations;
        if (!base) {
            for (int i = 0; i < 6; ++i) w[i].v = *(const V *)rotations.first[i];
        }
        for (int s = base / (4 * W); s < (base + n) / (4 * W); ++s, a += 4 * W) {
            constexpr int d = 3 * W - 16;
            X x = read(a), y = read(a + 16), z = read(a + d), t = read(a + 3 * W);
            transpose<4>(x, y, z, t);
            if constexpr (!Inv) apply(x, y, z, t, w[0], w[1], w[2]);
            transpose<1>(x, y, z, t);
            apply(x, y, z, t, w[3], w[4], w[5]);
            transpose<1>(x, y, z, t);
            if constexpr (Inv) apply(x, y, z, t, w[0], w[1], w[2]);
            transpose<4>(x, y, z, t);
            write(a, x, !Inv); write(a + 16, y, !Inv);
            write(a + d, z, !Inv); write(a + 3 * W, t, !Inv);
            const auto *step = rotations.step[ctz(~unsigned(s))];
            for (int i = 0; i < 6; ++i) w[i] = (w[i] * step[i]).cut(M);
        }
    }
#endif

    static FIRIEXP_NTT_FN void half(Mint *a, int n) {
        n /= 2;
        for (int i = 0; i < n; i += W) {
            X x = read(a + i), y = read(a + i + n);
            write(a + i, x + y, true);
            write(a + i + n, x - y, true);
        }
    }

    static FIRIEXP_NTT_FN U stage(Mint *a, int k, int base, int len, U r, bool last) {
        int p = 1 << (k - 2);
        for (int s = base >> k; s < ((base + len) >> k); ++s, a += 4 * p) {
            U r2 = r * r % M;
            Factor f(r), g(r2), h(r2 * r % M);
            for (int j = 0; j < p; j += W) {
                Mint *q = a + j;
                X x = read(q), y = read(q + p), z = read(q + 2 * p), t = read(q + 3 * p);
                apply(x, y, z, t, f, g, h);
                write(q, x, last); write(q + p, y, last);
                write(q + 2 * p, z, last); write(q + 3 * p, t, last);
            }
            r = r * roots.rate[ctz(~unsigned(s))] % M;
        }
        return r;
    }

    static FIRIEXP_NTT_FN void run(Mint *a, int n) {
        int h = ctz(n);
        constexpr int block = 12;
        if (h % 2 && !Inv) half(a, n);
        int top = h & ~1;
        U rot[16]{};
        X w[6]{};
        for (int pass = 0; pass < 2; ++pass) {
            bool whole = pass == Inv;
            if (whole && top <= block) continue;
            int low = whole ? block + 2 : (W == 1 ? 2 : 6);
            int high = whole ? top : min(block, top);
            int len = whole ? n : min(1 << block, n);
            for (int base = 0; base < n; base += len) {
                if constexpr (Inv && W > 1) if (!whole) tail(a + base, len, base, w);
                for (int k = Inv ? low : high; low <= k && k <= high; k += Inv ? 2 : -2) {
                    rot[k / 2] = stage(a + base, k, base, len, base ? rot[k / 2] : 1, Inv && k == h);
                }
                if constexpr (!Inv && W > 1) if (!whole) tail(a + base, len, base, w);
            }
        }
        if (h % 2 && Inv) half(a, n);
    }
};

#undef FIRIEXP_NTT_FN
#undef FIRIEXP_NTT_SIMD
#endif

/**
 * @brief NTT の基数 4 バタフライ
 */
