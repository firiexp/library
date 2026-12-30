#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_OFFLINE_RANGE_DISTINCT_CPP

#include "../internal/range_distinct.cpp"
#include "../segmenttree/binaryindexedtree.cpp"

template<class T, class Read, class Write>
inline void offline_range_distinct(const vector<T>& values, int q, Read read, Write write) {
    assert(q >= 0);
    if (!q) return;
    vector<int> prev;
    int kinds = range_distinct_detail::previous(values, prev);
    int n = values.size();
    auto [low, high] = kinds == n || kinds == 1 ? make_pair(kinds, kinds) : range_distinct_detail::gaps(prev);
    if (low == high || high <= 64) {
        vector<unsigned long long> masks;
        if (low < high) masks = range_distinct_detail::repeat_masks(prev);
        for (int i = 0; i < q; ++i) {
            auto [l, r] = read();
            assert(0 <= l && l <= r && r <= n);
            int len = r - l;
            if (len > low) len = len >= high ? kinds :
                len - range_distinct_detail::popcount(masks[r] & ((1ULL << len) - 1));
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
                    int x = range_distinct_detail::popcount(mask);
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
