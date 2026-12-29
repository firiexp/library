#ifndef FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_CHARACTERISTIC_POLYNOMIAL_CPP
#define FIRIEXP_LIBRARY_MATH_LINEAR_ALGEBRA_CHARACTERISTIC_POLYNOMIAL_CPP

#include "../../util/internal/simd.cpp"

namespace characteristic_polynomial_detail {
#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("avx2"))) inline void fold(unsigned long long *dst, unsigned long long sub, int n) {
    using V = unsigned long long __attribute__((vector_size(32)));
    int i = 0;
    for (; n - i >= 4; i += 4) {
        V x;
        __builtin_memcpy(&x, dst + i, sizeof(x));
        x -= (-(x >> 63)) & sub;
        __builtin_memcpy(dst + i, &x, sizeof(x));
    }
    for (; i < n; ++i) dst[i] -= (0 - (dst[i] >> 63)) & sub;
}

template<class T>
__attribute__((target("avx2"))) inline void add(unsigned long long *dst, const T *src, unsigned f, int n) {
    using V = unsigned long long __attribute__((vector_size(32)));
    using I = int __attribute__((vector_size(32)));
    V scale{f, f, f, f};
    int i = 0;
#pragma GCC unroll 4
    for (; n - i >= 4; i += 4) {
        V x, v{src[i].value(), src[i + 1].value(), src[i + 2].value(), src[i + 3].value()};
        __builtin_memcpy(&x, dst + i, sizeof(x));
        x += (V)__builtin_ia32_pmuludq256((I)v, (I)scale);
        __builtin_memcpy(dst + i, &x, sizeof(x));
    }
    for (; i < n; ++i) dst[i] += 1ULL * f * src[i].value();
}
#endif

inline constexpr int small_limit = 7;

template<class T>
inline vector<T> small(const vector<vector<T>> &a) {
    int n = int(a.size());
    vector<T> p(n + 1, T(0));
    p[0] = T(1);
    for (int k = 0; k < n; ++k) {
        T v[small_limit], w[small_limit];
        for (int i = 0; i < k; ++i) v[i] = a[i][k];
        p[k + 1] = T(1);
        for (int j = k; j >= 0; --j) {
            T x = j ? p[j - 1] : T(0);
            x -= p[j] * a[k][k];
            if (j != k) for (int i = 0; i < k; ++i) x -= v[i] * a[k][i];
            if (j != k && j) {
                for (int i = 0; i < k; ++i) {
                    w[i] = p[j] * a[i][k];
                    for (int l = 0; l < k; ++l) w[i] += a[i][l] * v[l];
                }
                copy_n(w, k, v);
            }
            p[j] = x;
        }
    }
    return p;
}

template<class T>
inline constexpr unsigned firiexp_canonical_modulus(const T *) { return 0; }
}

template<class T>
inline vector<T> characteristic_polynomial(vector<vector<T>> a) {
    using characteristic_polynomial_detail::firiexp_canonical_modulus;
    constexpr unsigned mod = firiexp_canonical_modulus(static_cast<const T *>(nullptr));
    assert(a.size() < size_t(numeric_limits<int>::max()));
    int n = int(a.size());
    for ([[maybe_unused]] const auto &row : a) assert(row.size() == a.size());
    auto zero = [](const T &x) { return x == T(0); };
    if (n <= characteristic_polynomial_detail::small_limit)
        return characteristic_polynomial_detail::small(a);
    vector<int> end(n);
    for (int r = n; r > 0; ) {
        int l = r - 1;
        for (int i = l; l > 0 && i >= l; --i) {
            l = int(find_if_not(a[i].begin(), a[i].begin() + l, zero) - a[i].begin());
        }
        for (int i = l; i < r; i = end[i]) {
            int h = i + 1;
            for (int j = i; j < h && h < r; ++j) {
                int t = r;
                while (t > h && zero(a[j][t - 1])) --t;
                h = t;
            }
            end[i] = h;
        }
        r = l;
    }
    vector<T> state(n, T(0)), inv(n, T(1));
    using Wide = unsigned long long;
    using Acc = conditional_t<(mod != 0), Wide, T>;
    constexpr Wide bound = mod - 1;
    constexpr Wide half = 1ULL << 63;
    vector<Acc> y(n);
    auto raw = [](const T &x) -> Acc {
        if constexpr (mod) return x.value();
        else return x;
    };
    auto reduced = [](const Acc &x) -> T {
        if constexpr (mod) return T(x % mod);
        else return x;
    };
    const bool simd = mod > 1 && mod <= (1u << 31) && n >= 16 && FIRIEXP_SIMD_HAS_AVX2();
    const Wide batch = mod > 1 ? (simd ? half - mod : ~0ULL - bound) / (bound * bound) : 1;
    Wide left = batch;
    auto add = [&](const vector<T> &src, T scale, int l, int r) {
        if constexpr (mod) {
            if (!left) {
#if FIRIEXP_HAS_X86_SIMD
                if (simd) characteristic_polynomial_detail::fold(y.data(), half / mod * mod, n);
                else
#endif
                for (auto &x : y) x %= mod;
                left = batch;
            }
            --left;
#if FIRIEXP_HAS_X86_SIMD
            if (simd) {
                characteristic_polynomial_detail::add(y.data() + l, src.data() + l, scale.value(), r - l);
                return;
            }
#endif
            Wide f = scale.value();
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC unroll 4
#endif
            for (int j = l; j < r; ++j) y[j] += f * src[j].value();
        } else {
            for (int j = l; j < r; ++j) y[j] += scale * src[j];
        }
    };
    T lead = T(1);
    int first = 0, chain = 0, m = 0;
    for (int k = 0; k < n; ++k) {
        if (k == m) {
            m = end[k];
            first = chain = k;
            lead = T(1);
            state[k] = T(1);
            if (m == k + 1) {
                for (int j = k; j > 0; --j) {
                    T x = state[j - 1];
                    x -= a[k][k] * state[j];
                    state[j] = x;
                }
                T x = T(0);
                x -= a[k][k] * state[0];
                state[0] = x;
                continue;
            }
            int i = k + 2;
            while (i < m && all_of(a[i].begin() + k, a[i].begin() + i - 1, zero)) ++i;
            if (i == m) {
                for (int j = k; j < m; ++j)
                    for (int t = k; t < j; ++t) swap(a[j][t], a[t][j]);
            }
            fill(state.begin() + k + 1, state.begin() + m, T(0));
        }
        left = batch;
        fill(y.begin() + first, y.begin() + m, raw(T(0)));
        for (int i = k; i < m; ++i) {
            T x = i == k ? lead : state[i];
            if (!zero(x)) add(a[i], x, first, m);
        }
        for (int i = 0; i < first; ++i) y[i] = raw(i ? state[i - 1] : T(0));
        a[k].swap(state);
        if (!(lead == T(1))) inv[k] = T(1) / lead;
        end[k] = all_of(a[k].begin() + k + 1, a[k].begin() + m, zero) ? k + 1 : m;
        for (int i = first; i <= k; ++i) {
            int l = i < chain ? i + 1 : 0;
            T x = T(0);
            if (l < end[i]) x -= reduced(y[i]) * inv[i];
            y[i] = raw(i ? a[k][i - 1] : T(0));
            if (!zero(x)) add(a[i], x, l, end[i]);
        }
        for (int i = 0; i < m; ++i) state[i] = reduced(y[i]);
        if (k + 1 == m) continue;
        int pivot = k + 1;
        while (pivot < m && zero(state[pivot])) ++pivot;
        if (pivot == m) {
            lead = T(1);
            chain = k + 1;
        } else {
            if (pivot != k + 1) {
                swap(state[pivot], state[k + 1]);
                swap(a[pivot], a[k + 1]);
                for (int i = first; i < m; ++i) swap(a[i][pivot], a[i][k + 1]);
            }
            lead = state[k + 1];
        }
        state[k + 1] = T(1);
    }
    state.push_back(T(1));
    return state;
}

/**
 * @brief 特性多項式
 */

#endif
