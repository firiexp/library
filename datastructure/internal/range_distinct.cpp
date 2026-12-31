#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_INTERNAL_RANGE_DISTINCT_CPP

namespace range_distinct_detail {
template<class T>
inline int previous(const vector<T>& values, vector<int>& prev) {
    assert(values.size() <= size_t(numeric_limits<int>::max()));
    int n = values.size();
    auto nonincreasing = [](const T& a, const T& b) { return !(a < b); };
    if (adjacent_find(values.begin(), values.end(), nonincreasing) == values.end() ||
        adjacent_find(values.rbegin(), values.rend(), nonincreasing) == values.rend()) return n;
    prev.resize(n);
    if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
        using U = unsigned long long;
        T lo = values[0], hi = lo;
        for (T x : values) lo = min(lo, x), hi = max(hi, x);
        U width = U(hi) - U(lo);
        if (width < 2 * values.size()) {
            vector<int> last(width + 1, -1);
            int kinds = 0;
            for (int i = 0; i < n; ++i) {
                int &p = last[U(values[i]) - U(lo)];
                kinds += p == -1;
                prev[i] = p;
                p = i;
            }
            return kinds;
        }
        static const U multiplier = (chrono::steady_clock::now().time_since_epoch().count() * 0x9e3779b97f4a7c15ULL) | 1;
        int shift = 63;
        while ((1ULL << (64 - shift)) < 2 * values.size()) --shift;
        vector<int> slots(1ULL << (64 - shift), -1);
        size_t budget = 2 * values.size();
        int kinds = 0;
        for (int i = 0; i < n; ++i) {
            U key = values[i];
            size_t h = (key * multiplier) >> shift;
            while (slots[h] != -1 && values[slots[h]] != values[i]) {
                if (!--budget) break;
                h = (h + 1) & (slots.size() - 1);
            }
            if (!budget) break;
            prev[i] = slots[h];
            kinds += prev[i] == -1;
            slots[h] = i;
        }
        if (budget) return kinds;
    }
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int i, int j) {
        if (values[i] < values[j]) return true;
        if (values[j] < values[i]) return false;
        return i < j;
    });
    int kinds = 0;
    for (int i = 0; i < n; ++i) {
        int j = order[i];
        if (!i || values[order[i - 1]] < values[j]) {
            ++kinds;
            prev[j] = -1;
        } else prev[j] = order[i - 1];
    }
    return kinds;
}

inline int popcount(unsigned long long x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    int n = 0;
    for (; x; x &= x - 1) ++n;
    return n;
#endif
}

inline pair<int, int> gaps(const vector<int>& prev) {
    int n = prev.size(), low = n, high = 1;
    vector<char> repeated(size_t(n) + 1);
    for (int i = 0; i < n; ++i) {
        int p = prev[i];
        high = max(high, i - p);
        if (p >= 0) low = min(low, i - p);
        repeated[p + 1] = 1;
    }
    auto start = repeated.begin() + 1;
    int last = find(start, repeated.end(), 0) - start;
    return {low, max(high, n - last)};
}

inline vector<unsigned long long> repeat_masks(const vector<int>& prev) {
    vector<unsigned long long> masks(prev.size() + 1);
    for (int i = 0; i < int(prev.size()); ++i) {
        masks[i + 1] = masks[i] << 1;
        if (prev[i] >= 0 && i - prev[i] < 64) masks[i + 1] |= 1ULL << (i - prev[i]);
    }
    return masks;
}
}

#endif

/**
 * @brief 同じ値の出現位置と間隔
 */
