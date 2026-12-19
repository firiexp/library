#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_INVERSIONS_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_INVERSIONS_CPP

#include "../segmenttree/binaryindexedtree.cpp"
#include "../wavelet_matrix/wavelet_matrix_common.cpp"
#include "../../util/offline/mo.cpp"

namespace static_range_inversions_detail {
template<class T>
int compress(const vector<T>& a, vector<int>& rank) {
    int n = a.size();
    if constexpr (is_integral<T>::value && !is_same<T, bool>::value && sizeof(T) <= 8) {
        auto [lo, hi] = minmax_element(a.begin(), a.end());
        auto span = (unsigned long long)*hi - (unsigned long long)*lo;
        if (span < (unsigned)n) {
            for (int i = 0; i < n; ++i) rank[i] = a[i] - *lo;
            return (int)span + 1;
        }
        vector<T> values;
        wavelet_matrix_detail::compress_values(a, rank, values);
        return (int)values.size();
    } else {
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
        int kinds = 0;
        for (int i = 0; i < n; ++i) {
            if (!i || a[order[i - 1]] < a[order[i]]) ++kinds;
            rank[order[i]] = kinds - 1;
        }
        return kinds;
    }
}

struct PrefixCounts {
    int shift;
    vector<int> whole, part;

    PrefixCounts(int kinds, int shift)
        : shift(shift), whole((kinds >> shift) + 1), part(kinds + 1) {}

    void add(int x) {
        int block = (x >> shift) + 1;
        int end = min(part.size(), (size_t)block << shift);
        for (int j = x + 1; j < end; ++j) ++part[j];
        for (int j = block; j < (int)whole.size(); ++j) ++whole[j];
    }

    int less(int x) const {
        return whole[x >> shift] + part[x];
    }
};
}

template<class T>
vector<long long> static_range_inversions(const vector<T>& a, const vector<pair<int, int>>& ranges) {
    int n = a.size(), q = ranges.size();
    if (!q) return {};
    vector<long long> ans(q);
    vector<int> queries;
    queries.reserve(q);
    {
        Query::Order order{max(1, (int)(n / sqrt((double)q)))};
        vector<uint64_t> key(q);
        for (int id = 0; id < q; ++id) {
            auto [l, r] = ranges[id];
            assert(0 <= l && l <= r && r <= n);
            if (r - l < 2) continue;
            key[id] = order.key(Query(l, r, id));
            queries.push_back(id);
        }
        if (queries.empty() || is_sorted(a.begin(), a.end())) return ans;
        sort(queries.begin(), queries.end(), [&](int i, int j) { return key[i] < key[j]; });
    }

    vector<int> rank(n);
    int kinds = static_range_inversions_detail::compress(a, rank);
    long long moves = 0;
    int l = 0, r = 0;
    for (int id : queries) {
        auto [u, v] = ranges[id];
        moves += abs(l - u) + (long long)abs(r - v);
        l = u;
        r = v;
    }
    l = r = 0;
    int shift = 1;
    while ((2LL << (2 * shift)) < kinds) ++shift;
    long long table_work = 1LL * n * ((1 << shift) + (kinds >> shift));
    long long bit_limit = max(8LL * n, table_work / (8 * shift));
    if (moves <= bit_limit) {
        BIT<int> bit(kinds);
        long long inv = 0;
        int len = 0;
        auto change = [&](int i, int delta, bool left) {
            int x = rank[i];
            inv += delta * (left ? bit.sum(x) : len - bit.sum(x + 1));
            bit.add(x, delta);
            len += delta;
        };
        for (int id : queries) {
            auto [u, v] = ranges[id];
            while (l > u) change(--l, 1, true);
            while (r < v) change(r++, 1, false);
            while (l < u) change(l++, -1, true);
            while (r > v) change(--r, -1, false);
            ans[id] = inv;
        }
        return ans;
    }

    int m = queries.size();
    vector<int> left(n + 1, -1), right(n + 1, -1), next_left(m), next_right(m);
    for (int k = 0; k < m; ++k) {
        auto [u, v] = ranges[queries[k]];
        if (l != u) next_left[k] = exchange(left[r], k);
        if (r != v) next_right[k] = exchange(right[u], k);
        l = u;
        r = v;
    }

    static_range_inversions_detail::PrefixCounts counts(kinds, shift);
    vector<long long> increasing(n + 1), decreasing(n + 1);
    for (int i = 1; i <= n; ++i) {
        int x = rank[i - 1];
        increasing[i] = increasing[i - 1] + counts.less(x);
        decreasing[i] = decreasing[i - 1] + i - 1 - counts.less(x + 1);
        counts.add(x);
        auto apply = [&](int head, const vector<int>& next, bool greater) {
            for (int k = head; k != -1; k = next[k]) {
                int id = queries[k];
                auto prev = k ? ranges[queries[k - 1]] : pair<int, int>{};
                int from = greater ? prev.second : prev.first;
                int to = greater ? ranges[id].second : ranges[id].first;
                int first = min(from, to), last = max(from, to);
                long long count = 0;
                for (int j = first; j < last; ++j) count += counts.less(rank[j] + greater);
                if (greater) count = 1LL * i * (last - first) - count;
                ans[id] += from < to ? count : -count;
            }
        };
        apply(left[i], next_left, false);
        apply(right[i], next_right, true);
    }
    long long cross = 0;
    for (int id : queries) {
        auto [u, v] = ranges[id];
        cross += ans[id];
        ans[id] = decreasing[v] + increasing[u] - cross;
    }
    return ans;
}

#endif

/**
 * @brief 静的区間の転倒数
 */
