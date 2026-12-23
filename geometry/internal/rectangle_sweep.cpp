#ifndef FIRIEXP_LIBRARY_GEOMETRY_INTERNAL_RECTANGLE_SWEEP_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_INTERNAL_RECTANGLE_SWEEP_CPP

#include "../../util/internal/packed_radix.cpp"

namespace rectangle_sweep_detail {
    template<class Coord>
    struct Event {
        Coord x;
        int from, to;

        bool operator<(const Event &other) const {
            return x < other.x;
        }
    };

    template<class Rectangle, class Coord>
    vector<Event<uint32_t>> packed(const vector<Rectangle> &rects, Coord left, Coord bottom, vector<uint32_t> &ys) {
        int n = rects.size();
        vector<uint64_t> keys, buf;
        keys.reserve(2 * n);
        auto pack = [](Coord x, Coord lo, int i) {
            return uint64_t(uint32_t(x) - uint32_t(lo)) << 32 | i;
        };
        for (int i = 0; i < n; ++i) {
            keys.push_back(pack(rects[i].d, bottom, 2 * i));
            keys.push_back(pack(rects[i].u, bottom, 2 * i + 1));
        }
        packed_radix_detail::sort_by_high_word(keys, buf);
        vector<int> rank(2 * n);
        ys.reserve(2 * n);
        for (uint64_t k : keys) {
            uint32_t y = k >> 32;
            if (ys.empty() || ys.back() != y) ys.push_back(y);
            rank[uint32_t(k)] = int(ys.size()) - 1;
        }
        keys.clear();
        for (int i = 0; i < n; ++i) keys.push_back(pack(rects[i].l, left, i));
        for (int i = 0; i < n; ++i) keys.push_back(pack(rects[i].r, left, i + n));
        packed_radix_detail::sort_by_high_word(keys, buf);
        vector<uint64_t>().swap(buf);

        int shift = 0;
        while (((ys.size() - 2) >> shift) >= 64) ++shift;
        unsigned mask = (1u << shift) - 1;
        vector<Coord> right(((ys.size() - 2) >> shift) + 1, left);
        vector<Event<uint32_t>> events;
        events.reserve(2 * n);
        for (uint64_t key : keys) {
            uint32_t x = key >> 32;
            int i = uint32_t(key);
            bool add = i < n;
            if (!add) i -= n;
            int d = rank[2 * i], u = rank[2 * i + 1];
            if (add) {
                Coord r = rects[i].r;
                int k = d >> shift, last = (u - 1) >> shift;
                while (k <= last && right[k] >= r) ++k;
                if (k > last) {
                    rank[2 * i] = -1;
                    continue;
                }
                for (k = (d + mask) >> shift; k < (u >> shift); ++k) right[k] = max(right[k], r);
                events.push_back({x, d, u});
            } else if (d >= 0) {
                events.push_back({x, u, d});
            }
        }
        return events;
    }

    template<class Rectangle, class Coord>
    vector<Event<Coord>> comparison_events(const vector<Rectangle> &rects, vector<Coord> &ys) {
        int n = rects.size();
        vector<Event<Coord>> events;
        events.reserve(2 * n);
        for (int i = 0; i < n; ++i) {
            events.push_back({rects[i].d, 2 * i, 0});
            events.push_back({rects[i].u, 2 * i + 1, 0});
        }
        sort(events.begin(), events.end());
        vector<int> rank(2 * n);
        ys.reserve(2 * n);
        for (const auto &end : events) {
            if (ys.empty() || ys.back() < end.x) ys.push_back(end.x);
            rank[end.from] = (int)ys.size() - 1;
        }
        for (int i = 0; i < n; ++i) {
            int d = rank[2 * i], u = rank[2 * i + 1];
            events[2 * i] = {rects[i].l, d, u};
            events[2 * i + 1] = {rects[i].r, u, d};
        }
        return events;
    }

    template<bool Perimeter, class Result, class Rectangle, class F>
    Result run(const vector<Rectangle> &rects, F sweep) {
        if (rects.empty()) return 0;
        using Coord = decltype(rects[0].l);
        if constexpr (is_integral_v<Coord> && !is_same_v<Coord, bool> && is_integral_v<Result>) {
            if (rects.size() >= 1024) {
                auto [l, d, r, u] = rects[0];
                for (const auto &p : rects) {
                    l = min(l, p.l);
                    d = min(d, p.d);
                    r = max(r, p.r);
                    u = max(u, p.u);
                }
                using U = make_unsigned_t<Coord>;
                if (U(U(r) - U(l)) <= uint32_t(-1) && U(U(u) - U(d)) <= uint32_t(-1)) {
                    vector<uint32_t> ys;
                    auto events = packed(rects, l, d, ys);
                    return sweep(events, std::move(ys));
                }
            }
        }

        vector<Coord> ys;
        auto events = comparison_events(rects, ys);
        if constexpr (Perimeter) {
            sort(events.begin(), events.end(), [](const auto &a, const auto &b) {
                if (a.x == b.x) return (a.from < a.to) && (b.from > b.to);
                return a.x < b.x;
            });
        } else {
            sort(events.begin(), events.end());
        }
        return sweep(events, std::move(ys));
    }

    template<class Tree>
    void update(Tree &seg, int l, int r, int delta) {
        l += seg.sz;
        r += seg.sz;
        bool pull_left = false, pull_right = false;
        for (int width = 1; l < r; l >>= 1, r >>= 1, width <<= 1) {
            if (pull_left) pull_left = seg.pull(l - 1);
            if (pull_right) pull_right = seg.pull(r);
            if (l & 1) pull_left |= seg.apply(l++, width, delta);
            if (r & 1) pull_right |= seg.apply(--r, width, delta);
        }
        int left = pull_left ? l - 1 : 0;
        int right = pull_right ? r : 0;
        while (left != right) {
            if (left) left = seg.pull(left) ? left / 2 : 0;
            if (right) right = seg.pull(right) ? right / 2 : 0;
        }
        while (left && seg.pull(left)) left /= 2;
    }
}

#endif

/**
 * @brief 長方形の走査線処理
 */
