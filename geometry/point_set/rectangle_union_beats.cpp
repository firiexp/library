#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_RECTANGLE_UNION_BEATS_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_RECTANGLE_UNION_BEATS_CPP

#include "../../datastructure/segmenttree/weighted_range_chmax.cpp"
#include "area_of_union_of_rectangles.cpp"

class RectangleUnionBeats {
    using U = uint32_t;
    struct Rectangle {
        U left, right, bottom, top;
    };
    vector<Rectangle> rects;

    template<class T, class Key>
    static void order(vector<T>& a, Key key) {
        if (a.size() < 1024) {
            sort(a.begin(), a.end(), [&](const auto& p, const auto& q) { return key(p) < key(q); });
            return;
        }
        U bits = 0, first = key(a[0]);
        bool sorted = true;
        for (int i = 1; i < (int)a.size(); ++i) {
            bits |= first ^ key(a[i]);
            sorted &= key(a[i - 1]) <= key(a[i]);
        }
        if (sorted) return;
        vector<T> b(a.size());
        for (int shift = 0; bits; shift += 11, bits >>= 11) {
            if (!(bits & 2047)) continue;
            auto digit = [&](const T& p) { return (key(p) >> shift) & 2047; };
            int pos[2049] = {};
            for (const auto& p : a) ++pos[digit(p) + 1];
            for (int i = 1; i < 2048; ++i) pos[i] += pos[i - 1];
            for (const auto& p : a) b[pos[digit(p)]++] = p;
            a.swap(b);
        }
    }

    static uint64_t sweep(const vector<Rectangle>& a, vector<U> ys) {
        vector<int> end(a.size());
        for (int i = 0; i < (int)a.size(); ++i) end[i] = i;
        order(end, [&](int i) { return a[i].right; });
        AreaOfUnionOfRectangles<U, U>::SegmentTree seg(std::move(ys));
        U x = a[0].left;
        uint64_t area = 0;
        size_t i = 0;
        for (int j : end) {
            while (i < a.size() && a[i].left < a[j].right) {
                area += uint64_t(a[i].left - x) * seg.covered_length();
                x = a[i].left;
                seg.update(a[i].bottom, a[i].top, 1);
                ++i;
            }
            area += uint64_t(a[j].right - x) * seg.covered_length();
            x = a[j].right;
            seg.update(a[j].bottom, a[j].top, -1);
        }
        return area;
    }

    static U key(int x) { return U(x) ^ (1u << 31); }

public:
    void add_rectangle(int l, int d, int r, int u) {
        if (l < r && d < u) rects.push_back({key(l), key(r), key(d), key(u)});
    }

    uint64_t solve() const {
        if (rects.empty()) return 0;
        auto a = rects;
        order(a, [](const auto& p) { return p.left; });
        vector<U> ys;
        {
            struct End { U y; int id; };
            vector<End> ends;
            ends.reserve(2 * a.size());
            for (int i = 0; i < (int)a.size(); ++i) {
                ends.push_back({a[i].bottom, 2 * i});
                ends.push_back({a[i].top, 2 * i + 1});
            }
            order(ends, [](const End& p) { return p.y; });
            ys.reserve(ends.size());
            for (auto [y, id] : ends) {
                if (ys.empty() || ys.back() != y) ys.push_back(y);
                auto& p = a[id / 2];
                (id & 1 ? p.top : p.bottom) = ys.size() - 1;
            }
        }
        U size = ys.size() - 1;
        uint64_t work = 0;
        for (const auto& p : a) work += p.top - p.bottom;
        if (work <= 8 * a.size()) {
            vector<U> right(size);
            uint64_t area = 0;
            for (const auto& p : a) {
                for (U i = p.bottom; i < p.top; ++i) {
                    if (right[i] >= p.right) continue;
                    uint64_t delta = p.right - max(p.left, right[i]);
                    area += delta * (ys[i + 1] - ys[i]);
                    right[i] = p.right;
                }
            }
            return area;
        }
        int descents = 0;
        for (int i = 8; i < (int)a.size(); ++i) descents += a[i - 8].right >= a[i].right;
        if (5LL * descents <= 2LL * (int)a.size()) return sweep(a, std::move(ys));
        for (U i = 0; i < size; ++i) ys[i] = ys[i + 1] - ys[i];
        ys.pop_back();
        WeightedRangeChmax tree(ys);
        uint64_t area = 0;
        for (const auto& p : a) area += tree.chmax(p.bottom, p.top, p.right, p.left);
        return area;
    }
};

#endif

/**
 * @brief 長方形和集合面積(Segment Tree Beats)
 */
