#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_KTH_SMALLEST_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_KTH_SMALLEST_CPP

#include "../wavelet_matrix/wavelet_matrix_common.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

namespace offline_range_kth_smallest_detail {
using U = unsigned long long;

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("bmi2")))
inline int pick(U x, int k) {
    return __builtin_ctzll(_pdep_u64(1ULL << k, x));
}
#endif

inline int select(U x, int k) {
    assert(0 <= k && k < wavelet_matrix_detail::count_bits(x));
#if FIRIEXP_HAS_X86_SIMD
    if (FIRIEXP_SIMD_HAS_BMI2()) return pick(x, k);
#endif
    static constexpr auto table = []() {
        array<unsigned, 256> a{};
        for (int i = 1; i < 256; ++i) {
            int b = 0;
            while (!((i >> b) & 1)) ++b;
            a[i] = (a[i & (i - 1)] << 3) | b;
        }
        return a;
    }();
    U v = x - ((x >> 1) & 0x5555555555555555ULL);
    v = (v & 0x3333333333333333ULL) + ((v >> 2) & 0x3333333333333333ULL);
    constexpr U ones = 0x0101010101010101ULL;
    U sum = ((v + (v >> 4)) & (15 * ones)) * ones;
    U high = (sum + (127 - k) * ones) & (128 * ones);
#if defined(__GNUC__) || defined(__clang__)
    int base = __builtin_ctzll(high) - 7;
#else
    int base = 0;
    while ((high & 128) == 0) high >>= 8, base += 8;
#endif
    k -= int((sum << 8 >> base) & 255);
    return base + ((table[x >> base & 255] >> (3 * k)) & 7);
}

inline constexpr int width = FIRIEXP_HAS_X86_SIMD ? 8 : 1;

struct Batch {
    int l[width], r[width], k[width];
};

#if FIRIEXP_HAS_X86_SIMD
__attribute__((target("avx2")))
inline void move_batch(vector<Batch> &work, const int *pref, int mid) {
    auto offset = _mm256_set1_epi32(mid);
    for (auto &a : work) {
        auto l = _mm256_loadu_si256((__m256i *)a.l);
        auto r = _mm256_loadu_si256((__m256i *)a.r);
        auto k = _mm256_loadu_si256((__m256i *)a.k);
        auto x = _mm256_i32gather_epi32(pref, l, 4);
        auto y = _mm256_i32gather_epi32(pref, r, 4);
        auto d = _mm256_sub_epi32(y, x), mask = _mm256_cmpgt_epi32(d, k);
        l = _mm256_add_epi32(offset, _mm256_sub_epi32(l, x));
        r = _mm256_add_epi32(offset, _mm256_sub_epi32(r, y));
        _mm256_storeu_si256((__m256i *)a.l, _mm256_blendv_epi8(l, x, mask));
        _mm256_storeu_si256((__m256i *)a.r, _mm256_blendv_epi8(r, y, mask));
        _mm256_storeu_si256((__m256i *)a.k, _mm256_sub_epi32(k, _mm256_andnot_si256(mask, d)));
    }
}
#endif

template<class T, class Read, class Write>
inline void solve(const vector<T> &a, int q, Read &read, Write &write) {
    assert(!a.empty() && a.size() < ~0U / 2);
    int n = a.size();
    auto next = [&]() {
        auto [l, r, k] = read();
        assert(0 <= l && l < r && r <= n && 0 <= k && k < r - l);
        return array<int, 3>{l, r, k};
    };
    if (q <= 4) {
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            vector<T> row(a.begin() + l, a.begin() + r);
            nth_element(row.begin(), row.begin() + k, row.end());
            write(T(row[k]));
        }
        return;
    }
    if (is_sorted(a.begin(), a.end()) || is_sorted(a.rbegin(), a.rend())) {
        bool reversed = a.back() < a[0];
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            write(a[reversed ? r - 1 - k : l + k]);
        }
        return;
    }
    vector<int> cur;
    vector<T> vals;
    wavelet_matrix_detail::compress_values(a, cur, vals);
    constexpr int bits_per_field = 21;
    if (vals.size() <= 2) {
        int count = 0;
        for (int& x : cur) {
            count += 1 - x;
            x = count;
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            int zeros = cur[r - 1] - (l ? cur[l - 1] : 0);
            write(T(vals[k >= zeros]));
        }
        return;
    }

    if (vals.size() <= 4 && n < (1 << (bits_per_field - 1))) {
        constexpr U ones = 1 + (1ULL << bits_per_field) + (1ULL << (2 * bits_per_field));
        constexpr U high = ones << (bits_per_field - 1);
        vector<U> pref(n + 1);
        for (int i = 0; i < n; ++i) pref[i + 1] = pref[i] + (ones << (cur[i] * bits_per_field));
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            U counts = pref[r] - pref[l];
            U passed = ((high + ones * k) - counts) & high;
            int index = (passed * ones) >> (3 * bits_per_field - 1);
            write(T(vals[index]));
        }
        return;
    }

    int m = vals.size();
    if (n <= 256 && n * n * n <= 12LL * q) {
        vector<int> start(n);
        vector<unsigned char> sorted(n), table(n * (n + 1) * (n + 2) / 6);
        int pos = 0;
        for (int l = 0; l < n; ++l) {
            start[l] = pos;
            for (int i = 0; i < n - l; ++i) {
                int x = cur[l + i], j = i;
                while (j && sorted[j - 1] > x) {
                    sorted[j] = sorted[j - 1];
                    --j;
                }
                sorted[j] = x;
                copy_n(sorted.begin(), i + 1, table.begin() + pos);
                pos += i + 1;
            }
        }
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            write(T(vals[table[start[l] + (r - l) * (r - l - 1) / 2 + k]]));
        }
        return;
    }
    int extreme = -1;
    vector<int> offsets;
    if (n > 256 && m <= n / 16) {
        int x = cur[0], extreme_bits = 0;
        while ((1U << extreme_bits) < unsigned(m)) ++extreme_bits;
        if ((x == 0 || x == m - 1) && n - count(cur.begin(), cur.end(), x) <= n / max(32, extreme_bits)) {
            extreme = x;
            offsets.resize(n + 1);
            int kept = 0;
            for (int i = 0; i < n; ++i) {
                if (cur[i] != x) cur[kept++] = cur[i];
                offsets[i + 1] = kept;
            }
            cur.resize(kept);
        }
    }
    int len = cur.size();
    bool batch = n > 256 && extreme == -1;
    vector<Batch> work(batch ? (size_t(q) + width - 1) / width : 0);
    auto get = [&](int i) {
        const auto &t = work[i / width];
        int j = i % width;
        return array<int, 3>{t.l[j], t.r[j], t.k[j]};
    };
    if (batch) {
        bool same = true;
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = next();
            auto &t = work[i / width];
            int j = i % width;
            t.l[j] = l;
            t.r[j] = r;
            t.k[j] = k;
            same = same && l == work[0].l[0] && r == work[0].r[0];
        }
        if (same) {
            int l = work[0].l[0], r = work[0].r[0];
            vector<int> freq(m);
            for (int i = l; i < r; ++i) ++freq[cur[i]];
            int pos = 0;
            for (int i = 0; i < m; ++i) {
                if (!freq[i]) continue;
                cur[pos] = i;
                if (freq[i] > 1) fill_n(cur.begin() + pos + 1, freq[i] - 1, i);
                pos += freq[i];
            }
            for (int i = 0; i < q; ++i) write(T(vals[cur[get(i)[2]]]));
            return;
        }
    }
    bool compact = n <= 256 || m <= n / 64 || extreme != -1;
    if (!compact && m != n) {
        vector<int> freq(m);
        for (int x : cur) ++freq[x];
        vals.resize(n);
        for (int i = m - 1, end = n; i >= 0; --i) {
            int start = end - freq[i];
            if (freq[i] == 1) vals[start] = vals[i];
            else fill(vals.begin() + start, vals.begin() + end, T(vals[i]));
            freq[i] = end = start;
        }
        for (int &x : cur) x = freq[x]++;
        m = n;
    }
    int bits = 0;
    while ((1U << bits) < unsigned(m)) ++bits;
    int last = compact ? 1 : 6;
    int stride = batch ? 0 : len + 1;
    vector<int> table(size_t(len) + 1 + size_t(stride) * (bits - last));
    int *pref = table.data();
    {
        vector<int> high(len);
        for (int b = bits - 1; b >= last; --b) {
            int mid = 0;
            for (int i = 0; i < len; ++i) {
                int v = cur[i];
                cur[mid] = high[i - mid] = v;
                mid += 1 - ((v >> b) & 1);
                pref[i + 1] = mid;
            }
            copy_n(high.begin(), len - mid, cur.begin() + mid);
#if FIRIEXP_HAS_X86_SIMD
            if (FIRIEXP_SIMD_HAS_AVX2()) move_batch(work, pref, mid);
            else
#endif
            for (auto &p : work) for (int j = 0; j < width; ++j) {
                unsigned l = p.l[j], r = p.r[j], k = p.k[j];
                unsigned x = pref[l], y = pref[r], mask = -(k >= y - x);
                p.l[j] = x + ((mid + l - 2 * x) & mask);
                p.r[j] = y + ((mid + r - 2 * y) & mask);
                p.k[j] = k - ((y - x) & mask);
            }
            pref += stride;
        }
    }
    if (!compact) {
        vector<int>().swap(table);
        vector<U> masks(len + 1);
        for (int i = 0; i < len; ++i) masks[i + 1] = masks[i] ^ (1ULL << (cur[i] & 63));
        for (int i = 0; i < q; ++i) {
            auto [l, r, k] = get(i);
            int index = (cur[l] & ~63) | select(masks[l] ^ masks[r], k);
            write(T(vals[index]));
        }
        return;
    }
    for (int i = 0; i < len; ++i) pref[i + 1] = pref[i] + 1 - (cur[i] & 1);
    for (int i = 0; i < q; ++i) {
        auto [l, r, k] = batch ? get(i) : next();
        if (extreme != -1) {
            int count = r - l;
            l = offsets[l];
            r = offsets[r];
            if (extreme == 0) k -= count - (r - l);
            if (k < 0 || k >= r - l) {
                write(T(vals[extreme]));
                continue;
            }
        }
        for (auto row = table.data(); row != pref; row += stride) {
            int x = row[l], y = row[r];
            if (k < y - x) {
                l = x;
                r = y;
            } else {
                l = row[len] + (l - x);
                r = row[len] + (r - y);
                k -= y - x;
            }
        }
        int index = (cur[l] & ~1) | (k >= pref[r] - pref[l]);
        write(T(vals[index]));
    }
}
}

template<class T, class Read, class Write>
inline void offline_range_kth_smallest(const vector<T>& values, int q, Read read, Write write) {
    assert(q >= 0);
    if (q) offline_range_kth_smallest_detail::solve(values, q, read, write);
}

template<class T>
inline vector<T> offline_range_kth_smallest(const vector<T>& values, const vector<array<int, 3>>& queries) {
    assert(queries.size() <= ~0U / 2);
    vector<T> result;
    result.reserve(queries.size());
    auto read = [it = queries.begin()]() mutable { return *it++; };
    offline_range_kth_smallest(values, queries.size(), read, [&](const T& x) { result.push_back(x); });
    return result;
}

#endif

/**
 * @brief 区間内で k 番目に小さい値の一括計算
 */
