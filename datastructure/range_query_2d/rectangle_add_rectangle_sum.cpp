#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_RECTANGLE_SUM_CPP

#include "point_add_rectangle_sum.cpp"

template<class T, class Coord = int>
class RectangleAddRectangleSum {
    struct Coefficients {
        T w, xw, yw, xyw;
        Coefficients(int v = 0) : w(v), xw(v), yw(v), xyw(v) {}
        Coefficients(Coord x, Coord y, T weight)
            : w(weight), xw(T(x) * w), yw(T(y) * w), xyw(T(x) * yw) {}

        Coefficients& operator+=(const Coefficients& b) {
            w += b.w;
            xw += b.xw;
            yw += b.yw;
            xyw += b.xyw;
            return *this;
        }

        Coefficients operator-(const Coefficients& b) const {
            Coefficients c;
            c.w = w - b.w;
            c.xw = xw - b.xw;
            c.yw = yw - b.yw;
            c.xyw = xyw - b.xyw;
            return c;
        }

        T eval(Coord x, Coord y) const {
            return T(x) * (T(y) * w - yw) - T(y) * xw + xyw;
        }
    };

    struct Rectangle {
        Coord l, d, r, u;
        bool empty() const { return l == r || d == u; }
    };

    PointAddRectangleSum<Coefficients, Coord> solver;
    vector<Rectangle> queries;

public:
    void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w) {
        assert(l <= r && d <= u);
        if (l == r || d == u) return;
        solver.add_point(l, d, {l, d, w});
        solver.add_point(l, u, {l, u, -w});
        solver.add_point(r, d, {r, d, -w});
        solver.add_point(r, u, {r, u, w});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        assert(l <= r && d <= u);
        queries.push_back({l, d, r, u});
        if (queries.back().empty()) return;
        Coord low = numeric_limits<Coord>::lowest();
        solver.add_query(low, low, r, u);
        solver.add_query(low, low, l, u);
        solver.add_query(low, low, r, d);
        solver.add_query(low, low, l, d);
    }

    vector<T> solve() const {
        auto sums = solver.solve();
        vector<T> ans(queries.size(), T(0));
        int j = 0;
        for (int i = 0; i < (int)queries.size(); ++i) {
            const auto& q = queries[i];
            if (q.empty()) continue;
            ans[i] = sums[j].eval(q.r, q.u) - sums[j + 1].eval(q.l, q.u)
                   - sums[j + 2].eval(q.r, q.d) + sums[j + 3].eval(q.l, q.d);
            j += 4;
        }
        return ans;
    }
};

#endif

/**
 * @brief 操作順に処理する長方形加算・長方形和
 */
