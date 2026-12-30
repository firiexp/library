#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP

#include "range_contour_sum.cpp"

class RangeContourAdd : private range_contour_detail::Index {
    U delta_all = 0;

    void init(const vector<long long> &values) {
        assert(values.size() == paths.size());
        for (size_t v = 0; v < paths.size(); ++v) bit[path(v).center] = values[v];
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
        assert(0 <= v && size_t(v) < paths.size());
        if (l <= 0 && r >= span) {
            delta_all += x;
            return;
        }
        if (r == 1 && l < 1) {
            bit[path(v).center] += x;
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
        const auto &p = path(v);
        U answer = delta_all + bit[p.center];
        if (p.extra) answer += bit[p.center + p.size];
        ancestors(v, p, [&](const Branch &b, size_t center, int d) {
            if (b.other_size > 0) {
                for (int j = d + 1; j > 0; j &= j - 1)
                    answer += bit[center + b.offset + j - 1] + bit[center + j - 1];
            } else {
                for (int j = d + 1; j > 0; j &= j - 1) answer += bit[center + b.offset + j - 1];
            }
        });
        return answer;
    }
};

/**
 * @brief 木の距離区間加算・頂点値取得
 */

#endif
