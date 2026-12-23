#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_AREA_OF_UNION_OF_RECTANGLES_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_AREA_OF_UNION_OF_RECTANGLES_CPP

#include "../internal/rectangle_sweep.cpp"

template<class Coord = long long, class Area = long long>
struct AreaOfUnionOfRectangles {
    struct Rectangle {
        Coord l, d, r, u;
    };

private:
    template<class Length, class Y>
    struct SweepTree {
        vector<Y> ys;
        int sz = 1;
        vector<int> cover;
        vector<Length> length;

        explicit SweepTree(vector<Y> coordinates) : ys(std::move(coordinates)) {
            while (sz < (int)ys.size() - 1) sz <<= 1;
            cover.resize(2 * sz);
            length.assign(2 * sz, Area(0));
        }

        Area child_length(int k) const {
            return k < sz ? length[2 * k] + length[2 * k + 1] : Area(0);
        }

        bool apply(int k, int width, int delta) {
            cover[k] += delta;
            if (cover[k] == 0) {
                length[k] = child_length(k);
            } else if (cover[k] == 1 && delta > 0) {
                int start = k * width - sz;
                length[k] = Area(ys[start + width]) - Area(ys[start]);
            } else {
                return false;
            }
            return true;
        }

        bool pull(int k) {
            if (cover[k]) return false;
            length[k] = child_length(k);
            return true;
        }

        void update(int l, int r, int delta) {
            rectangle_sweep_detail::update(*this, l, r, delta);
        }

        Area covered_length() const {
            return length[1];
        }
    };

public:
    using SegmentTree = SweepTree<Area, Coord>;

    vector<Rectangle> rects;

    void add_rectangle(Coord l, Coord d, Coord r, Coord u) {
        if (l >= r || d >= u) return;
        rects.push_back({l, d, r, u});
    }

    Area solve() const {
        return rectangle_sweep_detail::run<false, Area>(rects, [](const auto &events, auto ys) {
            using Y = typename decltype(ys)::value_type;
            if constexpr (is_integral_v<Y> && !is_same_v<Y, bool> &&
                          is_integral_v<Area> && sizeof(Area) > sizeof(uint32_t)) {
                using U = make_unsigned_t<Y>;
                if (U(U(ys.back()) - U(ys.front())) <= uint32_t(-1))
                    return sweep<uint32_t>(events, std::move(ys));
            }
            return sweep<Area>(events, std::move(ys));
        });
    }

private:
    template<class Length, class Y>
    static Area sweep(const vector<rectangle_sweep_detail::Event<Y>> &events, vector<Y> &&ys) {
        SweepTree<Length, Y> seg(std::move(ys));
        Area ans = 0;
        Y prev_x = events[0].x;
        int i = 0;
        while (i < (int)events.size()) {
            Y x = events[i].x;
            ans += seg.covered_length() * (Area(x) - Area(prev_x));
            while (i < (int)events.size() && events[i].x == x) {
                const auto &e = events[i++];
                if (e.from < e.to) seg.update(e.from, e.to, 1);
                else seg.update(e.to, e.from, -1);
            }
            prev_x = x;
        }
        return ans;
    }
};

#endif

/**
 * @brief 長方形和集合面積(Area of Union of Rectangles)
 */
