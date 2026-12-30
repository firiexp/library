#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_STATIC_RECTANGLE_SUM_CPP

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
        assert(!(r < l) && !(u < d));
        queries.push_back({l, d, r, u});
    }

    vector<T> solve() const {
        assert(points.size() + 2ULL * queries.size() <= ~0U / 2);
        int n = points.size(), q = queries.size();
        auto empty = [&] { return vector<T>(q); };
        if (!n || !q) return empty();
        auto y = ranks(&Point::y, &Query::d, &Query::u);
        vector<int> events;
        {
            auto x = ranks(&Point::x, &Query::l, &Query::r);
            auto visit = [&](auto add) {
                for (int i = 0; i < n; ++i) add(x.point[i], -1 - i);
                for (int i = 0; i < q; ++i) {
                    auto [l, r] = x.range[i];
                    if (l == r || y.range[i].l == y.range[i].r) continue;
                    if (l) add(l, i);
                    add(r, i);
                }
            };
            vector<int> end(x.size + 1);
            visit([&](int pos, int) { ++end[pos]; });
            int total = 0;
            for (int &i : end) i = total += i;
            if (total == n) return empty();
            events.resize(total);
            visit([&](int pos, int i) { events[--end[pos]] = i; });
        }

        vector<T> ans = empty(), bit(y.size + 1);
        for (int i : events) {
            if (i < 0) {
                int p = -1 - i;
                for (size_t j = y.point[p] + 1; j < bit.size(); j += j & -j) bit[j] += points[p].w;
            } else {
                auto [l, r] = y.range[i];
                T lo{}, hi{};
                while (l != r) {
                    lo += bit[l];
                    hi += bit[r];
                    l &= l - 1;
                    r &= r - 1;
                }
                ans[i] = (hi - lo) - ans[i];
            }
        }
        return ans;
    }

private:
    struct Axis {
        struct Range { int l, r; };
        vector<int> point;
        vector<Range> range;
        int size;
    };

    Axis ranks(Coord Point::*key, Coord Query::*lo, Coord Query::*hi) const {
        if (points.size() > 2ULL * queries.size()) return compress<true>(key, lo, hi);
        return compress<false>(key, lo, hi);
    }

    template<bool edges>
    Axis compress(Coord Point::*key, Coord Query::*lo, Coord Query::*hi) const {
        vector<Coord> coords, values;
        if constexpr (edges) {
            coords.reserve(2 * queries.size());
            for (const auto &q : queries) {
                coords.push_back(q.*lo);
                coords.push_back(q.*hi);
            }
        } else {
            coords.reserve(points.size());
            for (const auto &p : points) coords.push_back(p.*key);
        }
        Axis a;
        wavelet_matrix_detail::compress_values(coords, a.point, values);
        vector<Coord>().swap(coords);
        a.size = values.size();
        a.range.reserve(queries.size());
        auto assign = [&](auto rank) {
            if constexpr (edges) {
                for (size_t i = 0; i < a.point.size(); i += 2)
                    a.range.push_back({a.point[i] + 1, a.point[i + 1] + 1});
                a.point.resize(points.size());
                for (size_t i = 0; i < points.size(); ++i) a.point[i] = rank(points[i].*key);
                ++a.size;
            } else {
                for (const auto &q : queries) a.range.push_back({rank(q.*lo), rank(q.*hi)});
            }
        };
        auto locate = [&](const Coord& x, int l, int len) {
            auto before = [&](const Coord &y) { return edges ? !(x < y) : y < x; };
            for (; len > 1; len -= len / 2) {
                int half = len / 2;
                if (before(values[l + half - 1])) l += half;
            }
            return l + int(before(values[l]));
        };
        if constexpr (is_integral_v<Coord> && sizeof(Coord) <= sizeof(unsigned long long)) {
            using U = unsigned long long;
            U width = U(values.back()) - U(values.front());
            int shift = 0;
            while ((width >> shift) > 2 * values.size()) ++shift;
            auto bucket = [&](Coord x) {
                return size_t((U(x) - U(values.front())) >> shift);
            };
            vector<int> begin((width >> shift) + 2);
            for (Coord v : values) ++begin[bucket(v) + 1];
            for (size_t i = 1; i < begin.size(); ++i) begin[i] += begin[i - 1];
            assign([&](Coord x) {
                if (U(x) - U(values.front()) > width) return x < values.front() ? 0 : a.size;
                size_t b = bucket(x);
                int l = begin[b];
                int r = begin[b + 1];
                if (r - l > 16 && U(values[r - 1]) - U(values[l]) == U(r - l - 1)) {
                    if (x < values[l]) return l;
                    if (values[r - 1] < x) return r;
                    return l + int(U(x) - U(values[l])) + edges;
                }
                return shift ? locate(x, l, r - l) : begin[b + edges];
            });
        } else {
            assign([&](const Coord& x) { return locate(x, 0, a.size); });
        }
        return a;
    }
};

#endif

/**
 * @brief 静的長方形和(Static Rectangle Sum)
 */
