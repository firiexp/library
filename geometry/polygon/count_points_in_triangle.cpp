#ifndef FIRIEXP_LIBRARY_GEOMETRY_POLYGON_COUNT_POINTS_IN_TRIANGLE_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POLYGON_COUNT_POINTS_IN_TRIANGLE_CPP

#include "../basic/int_point.cpp"

class CountPointsInTriangle {
    struct EdgeCounts {
        int below = 0;
        int below_or_on = 0;
    };

    vector<IntPoint> vertices;
    vector<int> coincident;
    vector<vector<EdgeCounts>> edges;

public:
    CountPointsInTriangle(const vector<IntPoint> &a, const vector<IntPoint> &b)
        : vertices(a), coincident(a.size()), edges(a.size()) {
        int n = a.size();
        for (auto &row : edges) row.resize(n);
        vector<IntPoint> rays;
        auto slope_less = [](IntPoint u, IntPoint v) {
            return (__int128)u.y * v.x < (__int128)v.y * u.x;
        };
        for (int i = 0; i < n; ++i) {
            rays.clear();
            for (IntPoint p : b) {
                if (a[i] < p) rays.push_back(p - a[i]);
                if (p == a[i]) ++coincident[i];
            }
            sort(rays.begin(), rays.end(), slope_less);
            for (int j = 0; j < n; ++j) {
                if (a[i] == a[j]) continue;
                int left = i, right = j;
                if (a[right] < a[left]) swap(left, right);
                auto direction = a[right] - a[left];
                auto [first, last] = equal_range(rays.begin(), rays.end(), direction, slope_less);
                int sign = i == left ? 1 : -1;
                edges[left][right].below += sign * (first - rays.begin());
                edges[left][right].below_or_on += sign * (last - rays.begin());
            }
        }
    }

    int count(int i, int j, int k) const {
        if (vertices[j] < vertices[i]) swap(i, j);
        if (vertices[k] < vertices[j]) swap(j, k);
        if (vertices[j] < vertices[i]) swap(i, j);
        auto turn = cross_i128(vertices[i], vertices[j], vertices[k]);
        if (turn == 0) return 0;
        const auto &ij = edges[i][j], &jk = edges[j][k], &ik = edges[i][k];
        if (turn > 0)
            return ik.below - ij.below_or_on - jk.below_or_on + coincident[k];
        return ij.below + jk.below - ik.below_or_on + coincident[k];
    }
};

#endif

/**
 * @brief 三角形に含まれる点の数クエリ
 */
