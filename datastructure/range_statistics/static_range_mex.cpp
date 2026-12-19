#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MEX_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_STATISTICS_STATIC_RANGE_MEX_CPP

#include "../segmenttree/segtree.cpp"

template<class Value>
vector<int> static_range_mex(const vector<Value>& a, const vector<pair<int, int>>& queries) {
    struct MinLastOccurrence {
        using T = int;
        static T f(T a, T b) { return min(a, b); }
        static T e() { return numeric_limits<int>::max(); }
    };
    int n = (int)a.size(), q = (int)queries.size();
    if (q == 0) return {};
    vector<int> head, result(q, -1);
    bool sorted = is_sorted(queries.begin(), queries.end(), [](const auto& x, const auto& y) {
        return x.second < y.second;
    });
    if (sorted || q < n / 8) {
        head.resize(q);
        iota(head.begin(), head.end(), 0);
        if (!sorted) {
            sort(head.begin(), head.end(), [&](int i, int j) {
                return queries[i].second < queries[j].second;
            });
        }
    } else {
        head.assign(n + 1, -1);
        for (int id = 0; id < q; ++id) {
            int r = queries[id].second;
            assert(0 <= r && r <= n);
            result[id] = exchange(head[r], id);
        }
    }
    SegmentTree<MinLastOccurrence> last(n + 1);
    for (int v = 0; v <= n; ++v) last.set_raw(v, -1);
    last.build();
    int right = 0;
    for (int id : head) {
        while (id != -1) {
            int next = result[id];
            auto [l, r] = queries[id];
            assert(0 <= l && l <= r && r <= n);
            while (right < r) {
                if (0 <= a[right] && a[right] <= n) last.set((int)a[right], right);
                ++right;
            }
            result[id] = last.search_right(0, [&](int position) { return position >= l; });
            id = next;
        }
    }
    return result;
}

#endif

/**
 * @brief 静的区間mex
 */
