#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_COMMON_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_COMMON_CPP

#include "../../util/internal/simd.cpp"

namespace wavelet_matrix_detail {

inline int count_bits(unsigned long long x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    int n = 0;
    for (; x; x &= x - 1) ++n;
    return n;
#endif
}

inline int popcount(unsigned long long x) {
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_POPCNT()) {
        unsigned long long result;
        __asm__ volatile("popcnt{q %1, %0| %0, %1}"
                         : "=r"(result) : "r"(x) : "cc");
        return (int)result;
    }
#endif
    return count_bits(x);
}

inline void popcount_pair(unsigned long long x,
                          unsigned long long y,
                          int &x_count, int &y_count) {
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_POPCNT()) {
        unsigned long long x_result, y_result;
        __asm__ volatile("popcnt{q %1, %0| %0, %1}"
                         : "=r"(x_result) : "r"(x) : "cc");
        __asm__ volatile("popcnt{q %1, %0| %0, %1}"
                         : "=r"(y_result) : "r"(y) : "cc");
        x_count = (int)x_result;
        y_count = (int)y_result;
        return;
    }
#endif
    x_count = count_bits(x);
    y_count = count_bits(y);
}

template<bool UsePopcount = false, bool Padded = false>
inline void rank1_pair(const unsigned long long *row,
                       const int *row_pref,
                       int l, int r, int &l1, int &r1) {
    l1 = row_pref[l >> 6];
    r1 = row_pref[r >> 6];
    auto bits = [&](int p) { return row[p >> 6] & ((1ULL << (p & 63)) - 1); };
    if constexpr (UsePopcount) {
        if (Padded || ((l & 63) && (r & 63))) {
            int x, y;
            popcount_pair(bits(l), bits(r), x, y);
            l1 += x;
            r1 += y;
        } else {
            if (l & 63) l1 += popcount(bits(l));
            if (r & 63) r1 += popcount(bits(r));
        }
    } else {
        if (Padded || (l & 63)) l1 += count_bits(bits(l));
        if (Padded || (r & 63)) r1 += count_bits(bits(r));
    }
}

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("popcnt,bmi2")))
inline void rank1_pair_bmi2(const unsigned long long *row, const int *row_pref, int l, int r,
                            int &l1, int &r1) {
    l1 = row_pref[l >> 6] + count_bits(__builtin_ia32_bzhi_di(row[l >> 6], l & 63));
    r1 = row_pref[r >> 6] + count_bits(__builtin_ia32_bzhi_di(row[r >> 6], r & 63));
}
#endif

template<class T>
inline void compress_generic(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    int n = v.size();
    vals.clear();
    vals.reserve(n);
    if constexpr (is_integral_v<T> || is_floating_point_v<T>) {
        vector<pair<T, int>> ord(n);
        for (int i = 0; i < n; ++i) ord[i] = {v[i], i};
        sort(ord.begin(), ord.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        for (const auto &[x, i] : ord) {
            if (vals.empty() || vals.back() < x) vals.push_back(x);
            cur[i] = int(vals.size()) - 1;
        }
    } else {
        vector<int> ord(n);
        for (int i = 0; i < n; ++i) ord[i] = i;
        sort(ord.begin(), ord.end(), [&](int i, int j) { return v[i] < v[j]; });
        for (int i : ord) {
            if (vals.empty() || vals.back() < v[i]) vals.push_back(v[i]);
            cur[i] = int(vals.size()) - 1;
        }
    }
}

template<class T>
inline void compress_integral(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    int n = v.size();
    if (is_sorted(v.begin(), v.end())) {
        vals.clear();
        vals.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (!i || v[i - 1] != v[i]) vals.push_back(v[i]);
            cur[i] = int(vals.size()) - 1;
        }
        return;
    }
    using U = conditional_t<(sizeof(T) <= 4), unsigned, unsigned long long>;
    T low = v[0], high = low;
    for (T x : v) {
        low = min(low, x);
        high = max(high, x);
        if (n <= 1024 && U(high) - U(low) > v.size()) return compress_generic(v, cur, vals);
    }
    U width = U(high) - U(low);
    vals.clear();
    if (width <= v.size()) {
        vector<int> rank(width + 1, -1);
        for (int i = 0; i < n; ++i) rank[U(v[i]) - U(low)] = i;
        vals.reserve(width + 1);
        for (int &i : rank) if (i >= 0) {
            vals.push_back(v[i]);
            i = int(vals.size()) - 1;
        }
        for (int i = 0; i < n; ++i) cur[i] = rank[U(v[i]) - U(low)];
        return;
    }
    const int bits = n < 65536 ? 11 : 16;
    const unsigned mask = (1u << bits) - 1;
    vector<int> count(mask + 1), buf(n);
    for (int i = 0; i < n; ++i) cur[i] = i;
    for (int shift = 0; width; shift += bits, width >>= bits) {
        auto digit = [&](T x) { return (U(x) - U(low)) >> shift & mask; };
        int buckets = width > mask ? mask + 1 : width + 1;
        fill_n(count.begin(), buckets, 0);
        for (T x : v) ++count[digit(x)];
        int sum = 0;
        for (int i = 0; i < buckets; ++i) {
            int c = count[i];
            count[i] = sum;
            sum += c;
        }
        for (int i : cur) buf[count[digit(v[i])]++] = i;
        cur.swap(buf);
    }
    vals.reserve(n);
    for (int i : cur) {
        if (vals.empty() || vals.back() != v[i]) vals.push_back(v[i]);
        buf[i] = int(vals.size()) - 1;
    }
    cur.swap(buf);
}

template<class T>
inline void compress_values(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    cur.resize(v.size());
    if (v.empty()) {
        vals.clear();
        return;
    }
    if constexpr (is_integral_v<T> && !is_same_v<T, bool> && sizeof(T) <= 8)
        compress_integral(v, cur, vals);
    else compress_generic(v, cur, vals);
}

}

#endif

/**
 * @brief Wavelet Matrix のビット演算と座標圧縮
 */
