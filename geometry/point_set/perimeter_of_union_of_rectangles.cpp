#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_PERIMETER_OF_UNION_OF_RECTANGLES_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_PERIMETER_OF_UNION_OF_RECTANGLES_CPP

#include "../internal/rectangle_sweep.cpp"

template<class Coord = long long, class Length = long long>
struct PerimeterOfUnionOfRectangles {
    struct Rectangle {
        Coord l, d, r, u;
    };

private:
    template<class Y>
    struct SweepTree {
        struct Node {
            conditional_t<is_same_v<Y, uint32_t> && is_integral_v<Length>, uint32_t, Length> length = 0;
            int cover = 0, parts = 0;
            bool left = false, right = false;
        };

        vector<Y> ys;
        int sz = 1;
        vector<Node> nodes;

        explicit SweepTree(vector<Y> coordinates) : ys(std::move(coordinates)) {
            while (sz < int(ys.size()) - 1) sz <<= 1;
            nodes.resize(2 * sz);
        }

        bool pull(int k) {
            auto &node = nodes[k];
            if (node.cover) return false;
            if (k >= sz) {
                node = {};
            } else {
                const auto &a = nodes[2 * k], &b = nodes[2 * k + 1];
                node.length = a.length + b.length;
                node.parts = a.parts + b.parts - (a.right && b.left);
                node.left = a.left;
                node.right = b.right;
            }
            return true;
        }

        bool apply(int k, int width, int delta) {
            auto &node = nodes[k];
            node.cover += delta;
            if (node.cover == 0) return pull(k);
            if (node.cover != 1 || delta < 0) return false;
            int start = k * width - sz;
            node.length = Length(ys[start + width]) - Length(ys[start]);
            node.parts = 1;
            node.left = node.right = true;
            return true;
        }

        void update(int l, int r, int delta) {
            rectangle_sweep_detail::update(*this, l, r, delta);
        }
    };

public:
    using SegmentTree = SweepTree<Coord>;

    vector<Rectangle> rects;

    void add_rectangle(Coord l, Coord d, Coord r, Coord u) {
        if (l < r && d < u) rects.push_back({l, d, r, u});
    }

    Length solve() const {
        return rectangle_sweep_detail::run<true, Length>(rects, [](const auto &events, auto ys) {
            using Y = typename decltype(ys)::value_type;
            SweepTree<Y> seg(std::move(ys));
            Length answer = 0;
            Y previous_x = events.front().x;
            for (auto [x, from, to] : events) {
                answer += Length(2) * seg.nodes[1].parts * (Length(x) - Length(previous_x));
                Length before = seg.nodes[1].length;
                if (from < to) seg.update(from, to, 1);
                else seg.update(to, from, -1);
                Length after = seg.nodes[1].length;
                answer += after < before ? before - after : after - before;
                previous_x = x;
            }
            return answer;
        });
    }
};

#endif

/**
 * @brief 長方形和集合の周長
 */
