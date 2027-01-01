#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_POINT_ADD_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_POINT_ADD_RECTANGLE_SUM_CPP

#include "detail/offline_rectangle_sweep.cpp"

template<class T, class Coord = int>
struct PointAddRectangleSum {
    struct Operation {
        int type;
        Coord x, y, z, u;
        T w;
    };

    vector<Operation> ops;

    void add_point(Coord x, Coord y, T w) {
        ops.push_back({0, x, y, x, y, w});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        offline_rectangle_detail::check(!(r < l) && !(u < d));
        ops.push_back({1, l, d, r, u, T(0)});
    }

    vector<T> solve() const {
        return offline_rectangle_detail::solve<false, T, Coord>(ops);
    }
};

#endif

/**
 * @brief 点加算長方形和(Point Add Rectangle Sum)
 */
