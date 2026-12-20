#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_COMMON_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_WAVELET_MATRIX_WAVELET_MATRIX_COMMON_CPP

#include "../../util/internal/simd.cpp"

namespace wavelet_matrix_detail {

inline int popcount(unsigned long long x) {
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_POPCNT()) {
        unsigned long long result;
        __asm__("popcnt{q %1, %0| %0, %1}"
                : "=r"(result) : "r"(x) : "cc");
        return (int)result;
    }
#endif
    return __builtin_popcountll(x);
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
    x_count = __builtin_popcountll(x);
    y_count = __builtin_popcountll(y);
}

template<bool UsePopcount = false>
inline void rank1_pair(const unsigned long long *row,
                       const int *row_pref,
                       int l, int r, int &l1, int &r1) {
    int l_block = l >> 6;
    l1 = row_pref[l_block];
    int l_rem = l & 63;
    int r_block = r >> 6;
    r1 = row_pref[r_block];
    int r_rem = r & 63;
    if (UsePopcount && l_rem && r_rem) {
        int l_count, r_count;
        popcount_pair(
                row[l_block] & ((1ULL << l_rem) - 1),
                row[r_block] & ((1ULL << r_rem) - 1),
                l_count, r_count);
        l1 += l_count;
        r1 += r_count;
        return;
    }
    if (l_rem) {
        auto word = row[l_block] & ((1ULL << l_rem) - 1);
        l1 += UsePopcount ? popcount(word) : __builtin_popcountll(word);
    }
    if (r_rem) {
        auto word = row[r_block] & ((1ULL << r_rem) - 1);
        r1 += UsePopcount ? popcount(word) : __builtin_popcountll(word);
    }
}

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("popcnt,bmi2")))
inline void rank1_pair_bmi2(const unsigned long long *row, const int *row_pref, int l, int r,
                                   int &l1, int &r1) {
    int l_block = l >> 6;
    l1 = row_pref[l_block] + __builtin_popcountll(__builtin_ia32_bzhi_di(row[l_block], l & 63));

    int r_block = r >> 6;
    r1 = row_pref[r_block] + __builtin_popcountll(__builtin_ia32_bzhi_di(row[r_block], r & 63));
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
