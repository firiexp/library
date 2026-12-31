#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_POINT_GET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_RECTANGLE_ADD_POINT_GET_CPP

#include "detail/offline_rectangle_sweep.cpp"

template<class T, class Coord = int>
struct RectangleAddPointGet {
    struct Operation {
        int type;
        Coord x, y, z, u;
        T w;
    };

    vector<Operation> ops;

    void add_rectangle(Coord l, Coord d, Coord r, Coord u, T w) {
        offline_rectangle_detail::check(!(r < l) && !(u < d));
        ops.push_back({0, l, d, r, u, w});
    }

    void add_query(Coord x, Coord y) {
        ops.push_back({1, x, y, 0, 0, 0});
    }

    vector<T> solve() const {
        if constexpr (is_integral_v<Coord> && !is_same_v<Coord, bool>) {
            if (!ops.empty()) {
                vector<T> answers;
                if (solve_dense(answers)) return answers;
            }
        }
        return offline_rectangle_detail::solve<true, T, Coord>(ops);
    }
private:
    bool solve_dense(vector<T> &answers) const {
        using U = make_unsigned_t<Coord>;
        auto distance = [](Coord lo, Coord hi) { return U(U(hi) - U(lo)); };
        Coord min_x = ops[0].x, max_x = min_x, min_y = ops[0].y, max_y = min_y;
        for (const auto &op : ops) {
            min_x = min(min_x, op.x);
            max_x = max(max_x, op.x);
            min_y = min(min_y, op.y);
            max_y = max(max_y, op.y);
            if (op.type == 0) {
                min_x = min(min_x, op.z);
                max_x = max(max_x, op.z);
                min_y = min(min_y, op.u);
                max_y = max(max_y, op.u);
            }
            if (distance(min_x, max_x) >= 64 || distance(min_y, max_y) >= 64) return false;
        }
        int width = int(distance(min_x, max_x)) + 2;
        int height = int(distance(min_y, max_y)) + 2;
        if (width * height > int(ops.size())) return false;
        vector<T> bit(width * height, T(0));
        auto add = [&](int x, int y, const T &weight) {
            for (int i = x; i < width; i += i & -i) {
                for (int j = y; j < height; j += j & -j) bit[i * height + j] += weight;
            }
        };
        for (const auto &op : ops) {
            int x = int(distance(min_x, op.x)) + 1;
            int y = int(distance(min_y, op.y)) + 1;
            if (op.type == 0) {
                int r = int(distance(min_x, op.z)) + 1;
                int u = int(distance(min_y, op.u)) + 1;
                if (x == r || y == u) continue;
                add(x, y, op.w);
                add(x, u, -op.w);
                add(r, y, -op.w);
                add(r, u, op.w);
            } else {
                T sum = 0;
                for (int i = x; i > 0; i -= i & -i) {
                    for (int j = y; j > 0; j -= j & -j) sum += bit[i * height + j];
                }
                answers.push_back(sum);
            }
        }
        return true;
    }

};

#endif

/**
 * @brief 長方形加算点取得(Rectangle Add Point Get)
 */
