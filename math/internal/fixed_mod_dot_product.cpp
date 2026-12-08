#if !defined(FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_CPP) || defined(FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED)
#ifndef FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_SCOPED
#define FIRIEXP_LIBRARY_MATH_INTERNAL_FIXED_MOD_DOT_PRODUCT_CPP
#endif

template<unsigned Mod>
struct FixedModDotProduct {
    using Wide = unsigned long long;
    static constexpr Wide max_term = 1ULL * (Mod - 1) * (Mod - 1);
    static constexpr Wide safe_terms = Mod == 1 ? 64 : (~0ULL - (Mod - 1)) / max_term;
    static constexpr size_t batch = safe_terms < 64 ? safe_terms : 64;

    template<bool Pair>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    static pair<unsigned, unsigned> scalar(const unsigned *a, const unsigned *b, size_t stride, size_t n) {
        Wide first = 0, second = 0;
        size_t k = 0;
        for (; n - k >= batch; k += batch) {
            Wide acc0 = 0, acc1 = 0;
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 64
#endif
            for (size_t t = 0; t < batch; ++t) {
                acc0 += Wide(a[k + t]) * b[k + t];
                if constexpr (Pair) acc1 += Wide(a[k + t]) * b[stride + k + t];
            }
            first += acc0 % Mod;
            if (first >= Mod) first -= Mod;
            if constexpr (Pair) {
                second += acc1 % Mod;
                if (second >= Mod) second -= Mod;
            }
        }
        for (; k < n; ++k) {
            first += Wide(a[k]) * b[k];
            if constexpr (Pair) second += Wide(a[k]) * b[stride + k];
        }
        return {first % Mod, second % Mod};
    }

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    using Lanes = Wide __attribute__((vector_size(32)));
    using Words = int __attribute__((vector_size(32)));

    __attribute__((target("avx2"))) static Lanes load(const unsigned *p) {
        Lanes v;
        __builtin_memcpy(&v, p, sizeof(v));
        return v;
    }
    __attribute__((target("avx2"))) static Lanes products(Lanes a, Lanes b) {
        return (Lanes)__builtin_ia32_pmuludq256((Words)a, (Words)b)
             + (Lanes)__builtin_ia32_pmuludq256((Words)(a >> 32), (Words)(b >> 32));
    }

    template<bool Pair>
    __attribute__((target("avx2"))) static pair<unsigned, unsigned> avx2(
            const unsigned *a, const unsigned *b, size_t stride, size_t n) {
        Wide first = 0, second = 0;
        size_t k = 0;
        for (; n - k >= batch; k += batch) {
            Lanes acc0{}, acc1{};
            size_t t = 0;
            for (; t + 8 <= batch; t += 8) {
                Lanes left = load(a + k + t);
                acc0 += products(left, load(b + k + t));
                if constexpr (Pair) acc1 += products(left, load(b + stride + k + t));
            }
            first += acc0[0] + acc0[1] + acc0[2] + acc0[3];
            if constexpr (Pair) second += acc1[0] + acc1[1] + acc1[2] + acc1[3];
            for (; t < batch; ++t) {
                first += Wide(a[k + t]) * b[k + t];
                if constexpr (Pair) second += Wide(a[k + t]) * b[stride + k + t];
            }
            first %= Mod;
            if constexpr (Pair) second %= Mod;
        }
        for (; k < n; ++k) {
            first += Wide(a[k]) * b[k];
            if constexpr (Pair) second += Wide(a[k]) * b[stride + k];
        }
        return {first % Mod, second % Mod};
    }
#endif

    template<class T>
    static void row(const unsigned *a, const unsigned *b, size_t stride, size_t n, size_t cols, T *out) {
        auto write = [&](auto single, auto paired) {
            size_t j = 0;
            for (; j + 1 < cols; j += 2) {
                auto values = paired(a, b + j * stride, stride, n);
                out[j].value() = values.first;
                out[j + 1].value() = values.second;
            }
            if (j < cols) out[j].value() = single(a, b + j * stride, stride, n).first;
        };
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (batch >= 8 && __builtin_cpu_supports("avx2")) {
            write(avx2<false>, avx2<true>);
            return;
        }
#endif
        write(scalar<false>, scalar<true>);
    }

    template<class Rows>
    static void transpose_raw(const Rows &rows, unsigned *dst, size_t n, size_t m, size_t stride) {
        size_t tile = m >= 256 ? 16 : m;
        for (size_t first = 0; first < m; first += tile) {
            size_t end = m - first < tile ? m : first + tile;
            for (size_t i = 0; i < n; ++i) {
                for (size_t j = first; j < end; ++j) dst[j * stride + i] = rows[i][j].value();
            }
        }
    }
};

#endif

/**
 * @brief 固定 mod の行列積に使う内積
 */
