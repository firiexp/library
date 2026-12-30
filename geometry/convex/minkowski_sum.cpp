#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_MINKOWSKI_SUM_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_MINKOWSKI_SUM_CPP

#include "convex_hull.cpp"

inline vector<IntPoint> minkowski_sum(const vector<IntPoint> &a, const vector<IntPoint> &b) {
    if (a.empty() || b.empty()) return {};
    if (a.size() == 1 && b.size() == 1) return {a[0] + b[0]};
    auto extreme = [](const vector<IntPoint> &p, bool maximum) {
        auto before = [&](const IntPoint &x, const IntPoint &y) { return maximum ? y < x : x < y; };
        bool up = before(p[0], p[1]);
        if (up && before(p[0], p.back())) return p.data();
        auto l = p.data() + 1, r = p.data() + p.size() - 1;
        while (l < r) {
            auto m = l + (r - l) / 2;
            bool later = up ? before(m[0], p[0]) && before(m[0], m[1])
                            : before(p[0], m[0]) || before(m[0], m[1]);
            if (later) r = m;
            else l = m + 1;
        }
        return l;
    };
    vector<IntPoint> result;
    assert(a.size() <= result.max_size() - b.size());
    result.reserve(a.size() + b.size());
    auto merge = [&](const IntPoint *p, const IntPoint *q, const IntPoint *stop_a, const IntPoint *stop_b) {
        auto end_a = a.data() + a.size(), end_b = b.data() + b.size();
        while (p != stop_a && q != stop_b) {
            result.emplace_back(p->x + q->x, p->y + q->y);
            auto u = p + 1 == end_a ? a.data() : p + 1;
            auto v = q + 1 == end_b ? b.data() : q + 1;
            auto x = *u - *p, y = *v - *q;
            auto d = convex_hull_detail::det(x.x, x.y, y.x, y.y);
            if (d > 0) p = u;
            else if (d < 0) q = v;
            else {
                p = u;
                q = v;
            }
        }
        while (p != stop_a) {
            result.push_back(*p + *q);
            if (++p == end_a) p = a.data();
        }
        while (q != stop_b) {
            result.push_back(*p + *q);
            if (++q == end_b) q = b.data();
        }
    };
    auto endpoints = [&](const vector<IntPoint> &p) {
        if (p.size() < 32) return minmax_element(p.data(), p.data() + p.size());
        return pair{extreme(p, false), extreme(p, true)};
    };
    auto [l, r] = endpoints(a);
    auto [u, v] = endpoints(b);
    merge(l, u, r, v);
    merge(r, v, l, u);
    return result;
}

#endif

/**
 * @brief 整数凸多角形のミンコフスキー和
 */
