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
        __asm__("popcnt{q %1, %0| %0, %1}"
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
        __asm__("popcnt{q %1, %0| %0, %1}"
                : "=r"(x_result) : "r"(x) : "cc");
        __asm__("popcnt{q %1, %0| %0, %1}"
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
    if (UsePopcount && (Padded || ((l & 63) && (r & 63)))) {
        int x, y;
        popcount_pair(bits(l), bits(r), x, y);
        l1 += x;
        r1 += y;
    } else {
        if (Padded || (l & 63)) l1 += UsePopcount ? popcount(bits(l)) : count_bits(bits(l));
        if (Padded || (r & 63)) r1 += UsePopcount ? popcount(bits(r)) : count_bits(bits(r));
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

template <class U>
auto encode_key(U x) -> typename make_unsigned<U>::type {
    using Key = typename make_unsigned<U>::type;
    Key key = static_cast<Key>(x);
    if constexpr (is_signed<U>::value) key ^= (Key(1) << (sizeof(U) * 8 - 1));
    return key;
}

template<class T>
void compress_generic(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    int n = (int)v.size();
    vector<pair<T, int>> ord(n);
    for (int i = 0; i < n; ++i) ord[i] = {v[i], i};
    sort(ord.begin(), ord.end(), [](const pair<T, int> &a, const pair<T, int> &b) {
        return a.first < b.first;
    });
    vals.clear();
    vals.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (vals.empty() || vals.back() < ord[i].first || ord[i].first < vals.back()) {
            vals.push_back(ord[i].first);
        }
        cur[ord[i].second] = (int)vals.size() - 1;
    }
}

template<class T>
void compress_small_integral(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    if (all_of(v.begin(), v.end(), [&](T x) { return x == v[0]; })) {
        vals.assign(1, v[0]);
        fill(cur.begin(), cur.end(), 0);
    } else compress_generic(v, cur, vals);
}

template<class T>
void compress_integral(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    int n = (int)v.size();
    using Key = typename make_unsigned<T>::type;
    vector<Key> keys(n);
    vector<int> ord(n), buf(n);
    Key min_key = encode_key(v[0]);
    Key max_key = min_key;
    for (int i = 0; i < n; ++i) {
        keys[i] = encode_key(v[i]);
        ord[i] = i;
        min_key = min(min_key, keys[i]);
        max_key = max(max_key, keys[i]);
    }

    const int B = 16;
    const int MASK = (1 << B) - 1;
    const int bucket_count = 1 << B;
    auto pass_count = [&](Key x) {
        int passes = 0;
        while (x) {
            ++passes;
            x >>= B;
        }
        return passes;
    };
    int passes = pass_count(min_key ^ max_key);
    int normalized_passes = pass_count(max_key - min_key);
    if (normalized_passes < passes) {
        for (int i = 0; i < n; ++i) keys[i] -= min_key;
        passes = normalized_passes;
    }

    vector<int> cnt(passes ? bucket_count : 0);
    for (int pass = 0; pass < passes; ++pass) {
        fill(cnt.begin(), cnt.end(), 0);
        int shift = pass * B;
        for (int i = 0; i < n; ++i) ++cnt[(keys[ord[i]] >> shift) & MASK];
        int sum = 0;
        for (int i = 0; i < bucket_count; ++i) {
            int count = cnt[i];
            cnt[i] = sum;
            sum += count;
        }
        for (int i = 0; i < n; ++i) {
            int id = ord[i];
            buf[cnt[(keys[id] >> shift) & MASK]++] = id;
        }
        ord.swap(buf);
    }

    vals.clear();
    vals.reserve(n);
    bool has_prev = false;
    Key prev = 0;
    for (int i = 0; i < n; ++i) {
        int id = ord[i];
        if (!has_prev || keys[id] != prev) {
            vals.push_back(v[id]);
            prev = keys[id];
            has_prev = true;
        }
        cur[id] = (int)vals.size() - 1;
    }
}

template<class T>
void compress_values(const vector<T> &v, vector<int> &cur, vector<T> &vals) {
    int n = (int)v.size();
    if (v.empty()) {
        vals.clear();
        return;
    }
    if constexpr (is_integral<T>::value && !is_same<T, bool>::value && sizeof(T) <= 8) {
        if (n <= 1024) compress_small_integral(v, cur, vals);
        else compress_integral(v, cur, vals);
    }
    else compress_generic(v, cur, vals);
}

}

#endif

/**
 * @brief Wavelet Matrix のビット演算と座標圧縮
 */
