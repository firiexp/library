#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_RECTANGLE_UNION_BEATS_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_RECTANGLE_UNION_BEATS_CPP

#include "../../datastructure/segmenttree/weighted_range_chmax.cpp"
#include "../../util/internal/packed_radix.cpp"

class RectangleUnionBeats {
    using U = uint32_t;
    struct Rectangle {
        U left, right, y[2];
    };
    vector<Rectangle> rects;

    static U key(int x) { return U(x) ^ (1u << 31); }

public:
    void add_rectangle(int l, int d, int r, int u) {
        if (l < r && d < u) rects.push_back({key(l), key(r), {key(d), key(u)}});
    }

    uint64_t solve() const {
        if (rects.empty()) return 0;
#if defined(assert)
        assert(rects.size() <= size_t(INT32_MAX) / 2);
#elif defined(LOCAL)
        if (rects.size() > size_t(INT32_MAX) / 2) std::abort();
#endif
        vector<uint64_t> xs;
        vector<U> ranks;
        vector<U> ys;
        int64_t work = 0;
        {
            vector<uint64_t> ends, buf;
            xs.reserve(rects.size());
            for (U i = 0; i < rects.size(); ++i)
                xs.push_back(uint64_t(rects[i].left) << 32 | i);
            packed_radix_detail::sort_by_high_word(xs, buf);
            buf.clear();
            ends.reserve(2 * xs.size());
            for (U i = 0; i < xs.size(); ++i) {
                const auto& p = rects[U(xs[i])];
                xs[i] = uint64_t(p.left) << 32 | p.right;
                ends.push_back(uint64_t(p.y[0]) << 32 | 2 * i);
                ends.push_back(uint64_t(p.y[1]) << 32 | (2 * i + 1));
            }
            packed_radix_detail::sort_by_high_word(ends, buf);
            vector<uint64_t>().swap(buf);
            ranks.resize(2 * xs.size());
            ys.reserve(ends.size());
            U prev = ends[0] >> 32;
            for (uint64_t v : ends) {
                U y = v >> 32, id = U(v);
                if (y != prev) ys.push_back(y - prev);
                prev = y;
                U pos = ys.size();
                ranks[id] = pos;
                work += id & 1 ? int64_t(pos) : -int64_t(pos);
            }
        }
        U size = ys.size();
        if (work <= 8 * int64_t(xs.size())) {
            vector<U> right(size);
            uint64_t area = 0;
            for (U k = 0; k < xs.size(); ++k) {
                U l = xs[k] >> 32, r = U(xs[k]);
                for (U i = ranks[2 * k]; i < ranks[2 * k + 1]; ++i) {
                    if (right[i] >= r) continue;
                    uint64_t delta = r - max(l, right[i]);
                    area += delta * ys[i];
                    right[i] = r;
                }
            }
            return area;
        }
        WeightedRangeChmax tree(ys);
        uint64_t area = 0;
        for (U i = 0; i < xs.size(); ++i)
            area += tree.chmax(ranks[2 * i], ranks[2 * i + 1], U(xs[i]), xs[i] >> 32);
        return area;
    }
};

#endif

/**
 * @brief 長方形和集合面積(Segment Tree Beats)
 */
