#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP

#include "range_contour_sum.cpp"

class RangeContourAdd : private range_contour_detail::Index {
    void init(const vector<long long> &values) {
        assert(values.size() == paths.size());
        for (size_t v = 0; v < paths.size(); ++v) bit[paths[v].center] = values[v];
    }

public:
    RangeContourAdd(const vector<vector<int>> &g, const vector<long long> &values, int root = 0)
        : Index(g, root) {
        init(values);
    }

    RangeContourAdd(const vector<pair<int, int>> &edges, const vector<long long> &values, int root = 0)
        : Index(Adjacency(values.size(), edges), root) {
        init(values);
    }

    void add(int v, int l, int r, long long x) {
        if (r == 1 && l < 1) {
            bit[paths[v].center] += x;
            return;
        }
        range(v, l, r, [&](size_t offset, int size, int first, int last, bool neg) {
            U delta = neg ? -U(x) : U(x);
            for (; first < last; first |= first + 1) bit[offset + first] += delta;
            first = min(first, size);
            for (; last < first; last |= last + 1) bit[offset + last] -= delta;
        });
    }

    long long get(int v) const {
        const auto &p = paths[v];
        U answer = bit[p.center];
        if (p.extra) answer += bit[p.center + p.size];
        ancestors(p, [&](const Branch &b, int d) {
            if (b.other_size > 0) {
                for (int j = d + 1; j > 0; j &= j - 1)
                    answer += bit[b.offset + j - 1] + bit[b.other + j - 1];
            } else {
                for (int j = d + 1; j > 0; j &= j - 1) answer += bit[b.offset + j - 1];
            }
        });
        return answer;
    }
};

/**
 * @brief 木の距離区間加算・頂点値取得
 */

#endif
