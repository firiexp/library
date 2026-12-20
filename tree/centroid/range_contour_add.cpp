#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_ADD_CPP

#include "centroid_decomposition_query_helper.cpp"

class RangeContourAdd {
    CentroidDecompositionQueryHelper::Rows path, dist;
    vector<long long> initial;
    vector<size_t> offset;
    vector<unsigned long long> bit;

    template<class F>
    void for_each_row(int v, F f) const {
        auto ancestors = path[v], distances = dist[v];
        for (int i = 0; i < (int)ancestors.size(); ++i) {
            int d = distances[i];
            f(2 * size_t(ancestors[i]), d);
            if (i > 0) f(2 * size_t(ancestors[i - 1]) + 1, d);
        }
    }

    template<class Build>
    void build(Build build_tree) {
        if (initial.size() <= 1) return;
        {
            CentroidDecompositionQueryHelper cd(initial.size());
            build_tree(cd);
            path = move(cd.path);
            dist = move(cd.dist);
        }
        offset.resize(2 * initial.size() + 1);
        for (int v = 0; v < (int)initial.size(); ++v)
            for_each_row(v, [&](size_t row, int d) {
                offset[row + 1] = max(offset[row + 1], size_t(d) + 1);
            });
        partial_sum(offset.begin(), offset.end(), offset.begin());
        bit.resize(offset.back());
    }

public:
    RangeContourAdd(const vector<vector<int>> &g, vector<long long> values, int root = 0)
        : initial(move(values)) {
        assert(g.size() == initial.size());
        build([&](auto &cd) { cd.build_from(g, root); });
    }

    RangeContourAdd(const vector<pair<int, int>> &edges, vector<long long> values, int root = 0)
        : initial(move(values)) {
        build([&](auto &cd) {
            vector<int> degree(initial.size());
            for (auto [u, v] : edges) ++degree[u], ++degree[v];
            for (int v = 0; v < (int)initial.size(); ++v) cd.G[v].reserve(degree[v]);
            for (auto [u, v] : edges) cd.add_edge(u, v);
            cd.build(root);
        });
    }

    void add(int v, int l, int r, long long x) {
        if (l >= r || r <= 0 || l >= (int)initial.size()) return;
        if (r == 1 || initial.size() == 1) {
            initial[v] = (unsigned long long)initial[v] + x;
            return;
        }
        for_each_row(v, [&](size_t row, int d) {
            if (r <= d) return;
            size_t begin = offset[row], size = offset[row + 1] - begin;
            size_t left = max(l, d) - d;
            if (left >= size) return;
            size_t right = min(size, size_t(r - d));
            unsigned long long delta = x;
            if (row & 1) delta = -delta;
            for (; left < right; left |= left + 1) bit[begin + left] += delta;
            left = min(left, size);
            for (; right < left; right |= right + 1) bit[begin + right] -= delta;
        });
    }

    long long get(int v) const {
        if (bit.empty()) return initial[v];
        auto ancestors = path[v], distances = dist[v];
        unsigned long long answer = initial[v] + bit[offset[2 * size_t(v)]];
        for (int i = 1; i < (int)ancestors.size(); ++i) {
            size_t a = offset[2 * size_t(ancestors[i])];
            size_t b = offset[2 * size_t(ancestors[i - 1]) + 1];
            for (int j = distances[i] + 1; j > 0; j &= j - 1)
                answer += bit[a + j - 1] + bit[b + j - 1];
        }
        return answer;
    }
};

/**
 * @brief 木の距離区間加算・頂点値取得
 */

#endif
