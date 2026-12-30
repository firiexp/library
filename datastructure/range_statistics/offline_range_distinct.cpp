#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP

#include "../segmenttree/binaryindexedtree.cpp"

namespace offline_range_distinct_detail {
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

template<class T, class Read, class Write>
inline void offline_range_distinct(const vector<T>& values, int q, Read read, Write write) {
    assert(q >= 0);
    if (!q) return;
    vector<int> prev;
    int kinds = offline_range_distinct_detail::previous(values, prev);
    int n = values.size();
    auto [low, high] = kinds == n || kinds == 1 ? make_pair(kinds, kinds) : offline_range_distinct_detail::gaps(prev);
    if (low == high || high <= 64) {
        vector<unsigned long long> masks;
        if (low < high) masks = offline_range_distinct_detail::repeat_masks(prev);
        for (int i = 0; i < q; ++i) {
            auto [l, r] = read();
            assert(0 <= l && l <= r && r <= n);
            int len = r - l;
            if (len > low) len = len >= high ? kinds :
                len - offline_range_distinct_detail::popcount(masks[r] & ((1ULL << len) - 1));
            write(len);
        }
        return;
    }

    while (q > 0) {
        int batch = min(q, max(n, 8192));
        vector<pair<int, int>> queries(batch);
        vector<int> head;
        for (int i = 0; i < batch; ++i) {
            auto [l, r] = read();
            assert(0 <= l && l <= r && r <= n);
            if (r - l <= low) queries[i].first = r - l;
            else if (r - l >= high) queries[i].first = kinds;
            else {
                if (head.empty()) head.assign(size_t(n) + 1, -1);
                queries[i].second = head[r];
                head[r] = i;
                queries[i].first = l;
            }
        }
        if (!head.empty()) {
            vector<unsigned long long> marked(n / 64 + 1), higher[5];
            for (int i = 0; i < 5; ++i) higher[i].resize((n >> (8 + 2 * i)) + 1);
            BIT<int> count((n >> 16) + 1);
            int distinct = 0;
            for (int k = 0; k < n; ++k) {
                int p = prev[k];
                if (p < 0) ++distinct;
                else {
                    int block = p >> 6;
                    marked[block] |= 1ULL << (p & 63);
                    for (auto &row : higher) {
                        row[block >> 2] += 0x0001000100010000ULL << (16 * (block & 3));
                        block >>= 2;
                    }
                    count.add(block, 1);
                }
                for (int i = head[k + 1]; i != -1; i = queries[i].second) {
                    int l = queries[i].first;
                    int block = l >> 6;
                    auto mask = marked[block] & ((1ULL << (l & 63)) - 1);
                    int x = offline_range_distinct_detail::popcount(mask);
                    for (const auto &row : higher) {
                        x += (row[block >> 2] >> (16 * (block & 3))) & 65535;
                        block >>= 2;
                    }
                    queries[i].first = distinct - l + count.sum(block) + x;
                }
            }
        }
        for (auto x : queries) write(x.first);
        q -= batch;
    }
}

template<class T>
inline vector<int> offline_range_distinct(const vector<T>& values, const vector<pair<int, int>>& queries) {
    assert(queries.size() <= size_t(numeric_limits<int>::max()));
    vector<int> result;
    result.reserve(queries.size());
    int i = 0;
    offline_range_distinct(values, queries.size(), [&]() { return queries[i++]; },
                           [&](int x) { result.push_back(x); });
    return result;
}

#endif

/**
 * @brief 区間の種類数の一括計算 (静的、オフライン)
 */
