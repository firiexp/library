#ifndef FIRIEXP_LIBRARY_GEOMETRY_POLYGON_COUNT_POINTS_IN_TRIANGLE_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POLYGON_COUNT_POINTS_IN_TRIANGLE_CPP

#include "../basic/int_point.cpp"

class CountPointsInTriangle {
    struct EdgeCounts {
        int below = 0;
        int below_or_on = 0;
    };

    vector<int> rank, coincident;
    vector<vector<EdgeCounts>> edges;

public:
    CountPointsInTriangle(const vector<IntPoint> &a, const vector<IntPoint> &b) : rank(a.size()) {
        if (b.empty()) return;
        vector<int> order(a.size());
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
        vector<IntPoint> vertices;
        for (int i : order) {
            if (vertices.empty() || vertices.back() != a[i]) vertices.push_back(a[i]);
            rank[i] = (int)vertices.size() - 1;
        }
        int n = vertices.size();
        if (n < 3) return;
        auto between = [&](IntPoint p) { return vertices.front() < p && p < vertices.back(); };
        auto collinear = [&](IntPoint p) { return cross_i128(vertices.front(), vertices.back(), p) == 0; };
        if (all_of(vertices.begin(), vertices.end(), collinear) || none_of(b.begin(), b.end(), between)) {
            fill(rank.begin(), rank.end(), 0);
            return;
        }
        coincident.resize(n);
        edges.resize(n);
        for (int i = 0; i < n; ++i) edges[i].resize(n - i - 1);
        auto slope_less = [](IntPoint u, IntPoint v) {
            return (__int128)u.y * v.x < (__int128)v.y * u.x;
        };
        size_t block = 4ULL * n;
        vector<IntPoint> points, rays;
        for (size_t l = 0; l < b.size(); l += block) {
            size_t r = min(l + block, b.size());
            points.clear();
            for (size_t k = l; k < r; ++k) {
                if (between(b[k])) points.push_back(b[k]);
            }
            sort(points.begin(), points.end());
            size_t start = 0;
            for (int i = 0; i < n; ++i) {
                while (start < points.size() && !(vertices[i] < points[start])) {
                    if (vertices[i] == points[start]) ++coincident[i];
                    ++start;
                }
                if (start == points.size()) break;
                rays.resize(points.size() - start);
                for (size_t k = start; k < points.size(); ++k) rays[k - start] = points[k] - vertices[i];
                sort(rays.begin(), rays.end(), slope_less);
                auto add = [&](int x, int y, int sign) {
                    IntPoint direction = vertices[y] - vertices[x];
                    auto [first, last] = equal_range(rays.begin(), rays.end(), direction, slope_less);
                    EdgeCounts &e = edges[x][y - x - 1];
                    e.below += sign * (first - rays.begin());
                    e.below_or_on += sign * (last - rays.begin());
                };
                for (int j = 0; j < i; ++j) add(j, i, -1);
                for (int j = i + 1; j < n; ++j) add(i, j, 1);
            }
        }
    }

    int count(int i, int j, int k) const {
        int l = min(rank[i], rank[j]), r = max(rank[i], rank[j]), z = rank[k];
        i = min(l, z);
        j = min(r, max(l, z));
        k = max(r, z);
        if (i == j || j == k) return 0;
        const auto &ij = edges[i][j - i - 1], &jk = edges[j][k - j - 1], &ik = edges[i][k - i - 1];
        int above = ik.below - ij.below_or_on - jk.below_or_on;
        int below = ij.below + jk.below - ik.below_or_on;
        return max(0, max(above, below) + coincident[k]);
    }
};

#endif

/**
 * @brief 三角形に含まれる点の数クエリ
 */
