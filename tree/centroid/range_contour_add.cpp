#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP

#include "centroid_decomposition_query_helper.cpp"
#include "../../datastructure/segmenttree/binaryindexedtree.cpp"

class RangeContourAdd {
    CentroidDecompositionQueryHelper::Rows path, dist;
    vector<long long> initial;
    vector<int> max_distance;
    vector<BIT<unsigned long long>> diff;

    template<class F>
    void for_each_row(int v, F f) const {
        auto ancestors = path[v], distances = dist[v];
        for (int i = 0; i < (int)ancestors.size(); ++i) {
            int d = distances[i];
            f(2 * ancestors[i], d);
            if (i > 0) f(2 * ancestors[i - 1] + 1, d);
        }
    }

public:
    RangeContourAdd(const vector<vector<int>> &g, const vector<long long> &values)
        : initial(values), max_distance(2 * g.size(), -1) {
        {
            CentroidDecompositionQueryHelper cd(g.size());
            cd.G = g;
            cd.build();
            path = move(cd.path);
            dist = move(cd.dist);
        }
        for (int v = 0; v < (int)g.size(); ++v)
            for_each_row(v, [&](int row, int d) {
                max_distance[row] = max(max_distance[row], d);
            });
        diff.reserve(max_distance.size());
        for (int d : max_distance) diff.emplace_back(d + 1);
    }

    void add(int v, int l, int r, long long x) {
        if (l >= r) return;
        for_each_row(v, [&](int row, int d) {
            if (r <= d) return;
            int left = max(l, d) - d, right = r - d;
            unsigned long long delta = x;
            if (row & 1) delta = -delta;
            if (left <= max_distance[row]) diff[row].add(left, delta);
            if (right <= max_distance[row]) diff[row].add(right, -delta);
        });
    }

    long long get(int v) {
        unsigned long long answer = initial[v];
        for_each_row(v, [&](int row, int d) { answer += diff[row].sum(d + 1); });
        return answer;
    }
};

/**
 * @brief 木の距離区間加算・頂点値取得
 */

#endif
