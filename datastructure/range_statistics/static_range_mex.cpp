#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MEX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MEX_CPP

template<class Value>
vector<int> static_range_mex(const vector<Value>& a, const vector<pair<int, int>>& queries) {
    static_assert(numeric_limits<Value>::is_integer);
    static_assert(numeric_limits<unsigned long long>::digits == 64);
    assert(a.size() <= size_t(numeric_limits<int>::max()) && queries.size() <= size_t(numeric_limits<int>::max()));
    int n = a.size(), q = queries.size();
    if (q == 0) return {};
    int begin = n, end = 0, width = 0;
    bool sorted = true, same_left = true;
    for (int i = 0; i < q; ++i) {
        auto [l, r] = queries[i];
        assert(0 <= l && l <= r && r <= n);
        begin = min(begin, l);
        end = max(end, r);
        width = max(width, r - l);
        if (i && queries[i - 1].second > r) sorted = false;
        if (queries[0].first != l) same_left = false;
    }
    vector<int> result(q, 0);
    if (!width) return result;
    auto valid = [](Value v, int limit) {
        if constexpr (numeric_limits<Value>::is_signed) {
            if (v < 0) return false;
        }
        return v < static_cast<common_type_t<Value, int>>(limit);
    };
    auto process = [&](auto answer) {
        if (sorted) {
            for (int i = 0; i < q; ++i) result[i] = answer(i);
        } else if (1LL * q * (numeric_limits<unsigned>::digits - __builtin_clz(q)) <= end - begin) {
            vector<int> order(q);
            iota(order.begin(), order.end(), 0);
            sort(order.begin(), order.end(), [&](int i, int j) {
                return queries[i].second < queries[j].second;
            });
            for (int id : order) result[id] = answer(id);
        } else {
            vector<int> head(size_t(end - begin) + 1, -1);
            for (int id = 0; id < q; ++id) result[id] = exchange(head[queries[id].second - begin], id);
            for (int id : head) {
                while (id != -1) {
                    int next = result[id];
                    result[id] = answer(id);
                    id = next;
                }
            }
        }
    };
    int bound;
    {
        vector<unsigned long long> seen((size_t(width) + 63) / 64, 0);
        int right = begin;
        size_t block = 0;
        auto prefix_mex = [&](int r) {
            for (; right < r; ++right) if (valid(a[right], width)) {
                int v = int(a[right]);
                seen[v >> 6] |= 1ULL << (v & 63);
            }
            while (block < seen.size() && ~seen[block] == 0) ++block;
            if (block == seen.size()) return width;
            return min(width, int(64 * block) + __builtin_ctzll(~seen[block]));
        };
        if (same_left) {
            process([&](int id) { return prefix_mex(queries[id].second); });
            return result;
        }
        bound = prefix_mex(end);
    }
    if (bound == 0) return result;
    size_t base = 1;
    while (base < size_t(bound)) base <<= 1;
    vector<int> last(2 * base, -1);
    int right = begin;
    process([&](int id) {
        auto [l, r] = queries[id];
        for (; right < r; ++right) if (valid(a[right], bound)) {
            size_t p = base + int(a[right]);
            last[p] = right;
            while (p > 1) {
                int value = min(last[p], last[p ^ 1]);
                p >>= 1;
                if (value == last[p]) break;
                last[p] = value;
            }
        }
        if (last[base] < l) return 0;
        if (last[1] >= l) return bound;
        size_t p = 1;
        while (p < base) {
            p <<= 1;
            if (last[p] >= l) ++p;
        }
        return int(p - base);
    });
    return result;
}

#endif

/**
 * @brief 静的区間mex
 */
