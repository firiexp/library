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
        ops.push_back({1, x, y, x, y, T(0)});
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
        int queries = 0;
        Coord min_x = ops[0].x, max_x = min_x, min_y = ops[0].y, max_y = min_y;
        for (const auto &op : ops) {
            queries += op.type;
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
        if (size_t(width) * height > ops.size()) return false;
        if (!queries) return true;
        answers.reserve(queries);
        int first = 0;
        while (!ops[first].type) ++first;
        if (first < (width * height + 7) / 8) first = 0;
        vector<T> bit(width * height, T(0));
        auto add = [&](int i, int y, int u, const T &w) {
            for (; y < u; y += y & -y) bit[i * height + y] += w;
            for (; u < min(y, height); u += u & -u) bit[i * height + u] += -w;
        };
        auto build = [&] {
            for (int i = 1; i < width; ++i) {
                int p = i + (i & -i);
                if (p < width) {
                    for (int j = 1; j < height; ++j) bit[p * height + j] += bit[i * height + j];
                }
                for (int j = 1; j < height; ++j) {
                    int t = j + (j & -j);
                    if (t < height) bit[i * height + t] += bit[i * height + j];
                }
            }
        };
        for (int k = 0; k < (int)ops.size(); ++k) {
            const auto &op = ops[k];
            int x = int(distance(min_x, op.x)) + 1;
            int y = int(distance(min_y, op.y)) + 1;
            if (op.type == 0) {
                int r = int(distance(min_x, op.z)) + 1;
                int u = int(distance(min_y, op.u)) + 1;
                if (x == r || y == u) continue;
                if (k < first) {
                    bit[x * height + y] += op.w;
                    bit[x * height + u] += -op.w;
                    bit[r * height + y] += -op.w;
                    bit[r * height + u] += op.w;
                } else {
                    for (; x < r; x += x & -x) add(x, y, u, op.w);
                    for (; r < min(x, width); r += r & -r) add(r, y, u, -op.w);
                }
            } else {
                if (k == first && first) build();
                T sum(0);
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
