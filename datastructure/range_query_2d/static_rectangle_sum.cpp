#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_SUM_CPP

#include "../segmenttree/binaryindexedtree.cpp"
#include "../wavelet_matrix/wavelet_matrix_common.cpp"

template<class T, class Coord = int>
struct StaticRectangleSum {
    struct Point {
        Coord x, y;
        T w;
    };

    struct Query {
        Coord l, d, r, u;
    };

    vector<Point> points;
    vector<Query> queries;

    void add_point(Coord x, Coord y, T w) {
        points.push_back({x, y, w});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        queries.push_back({l, d, r, u});
    }

    vector<T> solve() const {
        int n = points.size(), q = queries.size();
        vector<T> ans(q, 0);
        if (!n || !q) return ans;
        auto x = ranks(&Point::x, &Query::l, &Query::r);
        auto y = ranks(&Point::y, &Query::d, &Query::u);
        vector<int> head(x.size + 1, -1), next(n + 2 * q);
        auto add = [&](int k, int id) {
            next[id] = head[k];
            head[k] = id;
        };
        for (int i = 0; i < n; ++i) add(x.point[i], i);
        for (int i = 0; i < q; ++i) {
            if (x.lo[i] == x.hi[i] || y.lo[i] == y.hi[i]) continue;
            add(x.lo[i], n + i);
            add(x.hi[i], n + q + i);
        }

        BIT<T> bit(y.size);
        for (int first : head) {
            for (int id = first; id != -1; id = next[id]) {
                if (id < n) {
                    bit.add(y.point[id], points[id].w);
                } else if (id < n + q) {
                    int i = id - n;
                    ans[i] = bit.sum(y.lo[i], y.hi[i]);
                } else {
                    int i = id - n - q;
                    ans[i] = bit.sum(y.lo[i], y.hi[i]) - ans[i];
                }
            }
        }
        return ans;
    }

private:
    struct Axis {
        vector<int> point, lo, hi;
        int size;
    };

    Axis ranks(Coord Point::*key, Coord Query::*lo, Coord Query::*hi) const {
        vector<Coord> coords, values;
        coords.reserve(points.size());
        for (const auto& p : points) coords.push_back(p.*key);
        Axis a;
        a.point.resize(points.size());
        wavelet_matrix_detail::compress_values(coords, a.point, values);
        a.size = values.size();

        auto assign = [&](auto rank) {
            a.lo.reserve(queries.size());
            a.hi.reserve(queries.size());
            for (const auto& query : queries) {
                a.lo.push_back(rank(query.*lo));
                a.hi.push_back(rank(query.*hi));
            }
        };
        if constexpr (is_integral_v<Coord> && sizeof(Coord) <= 8) {
            using U = unsigned long long;
            U width = U(values.back()) - U(values.front());
            int shift = 0;
            while ((width >> shift) > 2 * values.size()) ++shift;
            auto bucket = [&](Coord x) {
                return int((U(x) - U(values.front())) >> shift);
            };
            vector<int> begin((width >> shift) + 2);
            for (Coord v : values) ++begin[bucket(v) + 1];
            for (int i = 1; i < (int)begin.size(); ++i) begin[i] += begin[i - 1];
            assign([&](Coord x) {
                if (x <= values.front()) return 0;
                if (values.back() < x) return a.size;
                int b = bucket(x);
                int l = begin[b], r = begin[b + 1];
                if (!shift) return l;
                if (r == l + 1) return l + (values[l] < x);
                return int(lower_bound(values.begin() + l, values.begin() + r, x) - values.begin());
            });
        } else {
            assign([&](const Coord& x) {
                int l = 0;
                for (int len = a.size; len > 1; len -= len / 2) {
                    int half = len / 2;
                    if (values[l + half - 1] < x) l += half;
                }
                return l + (values[l] < x);
            });
        }
        return a;
    }
};

#endif

/**
 * @brief 静的長方形和(Static Rectangle Sum)
 */
