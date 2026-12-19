#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP

#include "../segmenttree/binaryindexedtree.cpp"

namespace offline_range_distinct_detail {
template<class T>
int previous(const vector<T>& values, vector<int>& prev) {
    int n = values.size();
    auto nonincreasing = [](const T& a, const T& b) { return !(a < b); };
    if (adjacent_find(values.begin(), values.end(), nonincreasing) == values.end() ||
        adjacent_find(values.rbegin(), values.rend(), nonincreasing) == values.rend()) return n;
    prev.resize(n);
    if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
        using U = unsigned long long;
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
            if (prev[i] == -1) ++kinds;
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
}

template<class T, class Read, class Write>
void offline_range_distinct(const vector<T>& values, int q, Read read, Write write) {
    assert(q >= 0);
    if (!q) return;
    int n = values.size();
    vector<int> prev;
    int kinds = offline_range_distinct_detail::previous(values, prev);
    if (kinds == n) {
        for (int i = 0; i < q; ++i) {
            auto [l, r] = read();
            assert(0 <= l && l <= r && r <= n);
            write(r - l);
        }
        return;
    }

    while (q > 0) {
        int batch = min(q, max(n, 8192));
        vector<int> head(n + 1, -1), next(batch), answer(batch);
        for (int i = 0; i < batch; ++i) {
            auto [l, r] = read();
            assert(0 <= l && l <= r && r <= n);
            next[i] = head[r];
            head[r] = i;
            answer[i] = l;
        }
        vector<unsigned long long> marked(n / 64 + 1);
        BIT<int> count(marked.size());
        int distinct = 0;
        for (int r = 1; r <= n; ++r) {
            int p = prev[r - 1];
            if (p < 0) ++distinct;
            else {
                marked[p >> 6] |= 1ULL << (p & 63);
                count.add(p >> 6, 1);
            }
            for (int i = head[r]; i != -1; i = next[i]) {
                int l = answer[i];
                auto mask = marked[l >> 6] & ((1ULL << (l & 63)) - 1);
                answer[i] = distinct - l + count.sum(l >> 6) + __builtin_popcountll(mask);
            }
        }
        for (int x : answer) write(x);
        q -= batch;
    }
}

template<class T>
vector<int> offline_range_distinct(const vector<T>& values, const vector<pair<int, int>>& queries) {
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
