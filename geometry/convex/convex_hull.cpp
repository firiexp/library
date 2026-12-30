#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_CPP

#include "../basic/int_point.cpp"

namespace convex_hull_detail {
using U = unsigned long long;
using I = long long;
inline constexpr int insertion_limit = 24;

inline auto det(I ax, I ay, I bx, I by) {
#if defined(__SIZEOF_INT128__)
    return __int128(ax) * by - __int128(ay) * bx;
#else
    auto product = [](I a, I b) {
        U x = a < 0 ? -U(a) : U(a), y = b < 0 ? -U(b) : U(b);
        U x0 = x & 0xffffffff, x1 = x >> 32, y0 = y & 0xffffffff, y1 = y >> 32;
        U mid = (x0 * y0 >> 32) + x0 * y1;
        U upper = (mid >> 32) + x1 * y1 + (((mid & 0xffffffff) + x1 * y0) >> 32);
        U lower = x * y;
        if ((a < 0) != (b < 0)) {
            lower = -lower;
            upper = -upper - (lower != 0);
        }
        return pair<U, U>{upper ^ (1ULL << 63), lower};
    };
    auto l = product(ax, by), r = product(ay, bx);
    return int(r < l) - int(l < r);
#endif
}

inline auto turn(const IntPoint &a, const IntPoint &b, const IntPoint &c) {
    return det(b.x - a.x, b.y - a.y, c.x - a.x, c.y - a.y);
}

template<class T, class Project>
inline void insertion_sort(T *ps, int n, Project point) {
    for (int i = 1; i < n; ++i) {
        T v = ps[i];
        int j = i;
        while (j && point(v) < point(ps[j - 1])) {
            ps[j] = ps[j - 1];
            --j;
        }
        ps[j] = v;
    }
}

template<class T, class Project>
inline void sort_points(T *ps, T *tmp, int n, Project point) {
    if (n <= insertion_limit) return insertion_sort(ps, n, point);
    auto axis = &IntPoint::x;
    long long lo = point(ps[0]).x, hi = lo;
    for (int i = 1; i < n; ++i) {
        lo = min(lo, point(ps[i]).x);
        hi = max(hi, point(ps[i]).x);
    }
    if (lo == hi) {
        axis = &IntPoint::y;
        lo = hi = point(ps[0]).y;
        for (int i = 1; i < n; ++i) {
            lo = min(lo, point(ps[i]).y);
            hi = max(hi, point(ps[i]).y);
        }
    }
    if (lo == hi) return;
    U range = U(hi) - U(lo);
    int shift = 0;
    while ((range >> shift) >= U(min(n / 4, 65536))) ++shift;
    auto bucket = [&](const T &v) { return int((U(point(v).*axis) - U(lo)) >> shift); };
    vector<int> start((range >> shift) + 2);
    for (int i = 0; i < n; ++i) ++start[bucket(ps[i])];
    for (int i = 1; i < int(start.size()); ++i) start[i] += start[i - 1];
    for (int i = n - 1; i >= 0; --i) tmp[--start[bucket(ps[i])]] = ps[i];
    for (int i = 1; i < int(start.size()); ++i) {
        int l = start[i - 1], len = start[i] - l;
        if (len > 1) sort_points(tmp + l, ps + l, len, point);
    }
    copy(tmp, tmp + n, ps);
}

#if defined(__GNUC__) || defined(__clang__)
template<auto cross, class T, class Get>
inline vector<T> tiny(const vector<IntPoint> &ps, int l, int r, Get get) {
    int n = int(ps.size());
    int order[insertion_limit], k = 0;
    order[k++] = l;
    auto split = [&](auto &&self, int a, int b, unsigned mask) -> void {
        decltype(cross(ps[0], ps[0], ps[0])) best = 0;
        int v = a;
        unsigned next = 0;
        for (; mask; mask &= mask - 1) {
            int i = __builtin_ctz(mask);
            auto cost = cross(ps[a], ps[b], ps[i]);
            next |= unsigned(cost < 0) << i;
            if (cost == best && ps[i] < ps[v]) v = i;
            v = cost < best ? i : v;
            best = min(best, cost);
        }
        if (!next) return;
        next ^= 1u << v;
        if (next) self(self, a, v, next);
        order[k++] = v;
        if (next) self(self, v, b, next);
    };
    unsigned low = 0, high = 0;
    for (int i = 0; i < n; ++i) {
        auto d = cross(ps[l], ps[r], ps[i]);
        low |= unsigned(d < 0) << i;
        high |= unsigned(d > 0) << i;
    }
    if ((!low || !high) && n >= 6) {
        int m = 1;
        for (unsigned mask = low | high; mask; mask &= mask - 1) order[m++] = __builtin_ctz(mask);
        insertion_sort(order + 1, m - 1, [&](int i) -> const IntPoint& { return ps[i]; });
        order[m++] = r;
        for (int j = 1; j < m; ++j) {
            int i = order[j];
            if (ps[i] == ps[order[k - 1]]) continue;
            while (k >= 2) {
                auto d = cross(ps[order[k - 2]], ps[order[k - 1]], ps[i]);
                if (low ? d > 0 : d < 0) break;
                --k;
            }
            order[k++] = i;
        }
        if (!low) reverse(order + 1, order + k);
    } else {
        if (low) split(split, l, r, low);
        order[k++] = r;
        if (high) split(split, r, l, high);
    }
    vector<T> out(k);
    for (int i = 0; i < k; ++i) out[i] = get(order[i]);
    return out;
}
#endif

template<bool Keep>
inline vector<int> candidates(const vector<IntPoint> &ps, I lo, U range) {
    int n = int(ps.size());
    int shift = 0;
    while ((range >> shift) >= U(min(1024, n / 12))) ++shift;
    auto bucket = [&](const IntPoint &p) { return int((U(p.x) - U(lo)) >> shift); };
    int width = int(range >> shift) + 1;
    constexpr I inf = I(~0ULL >> 1);
    struct Range {
        I low, high;
    };
    vector<Range> ys(width, {inf, -inf}), window(width);
    for (size_t i = 0; i < ps.size(); i += 1 + n / 65536) {
        const auto &p = ps[i];
        auto &v = ys[bucket(p)];
        v.low = min(v.low, p.y);
        v.high = max(v.high, p.y);
    }
    I l = inf, h = -inf;
    for (int i = 0; i < width; ++i) {
        window[i] = {l, h};
        l = min(l, ys[i].low);
        h = max(h, ys[i].high);
    }
    l = inf;
    h = -inf;
    for (int i = width - 1; i >= 0; --i) {
        window[i].low = max(window[i].low, l);
        window[i].high = min(window[i].high, h);
        l = min(l, ys[i].low);
        h = max(h, ys[i].high);
    }
    auto exterior = [&](const IntPoint &p) {
        int b = bucket(p);
        if (!Keep && !shift && ys[b].low < p.y && p.y < ys[b].high) return false;
        auto [y, z] = window[b];
        return Keep ? (p.y <= y || p.y >= z) : (p.y < y || p.y > z);
    };
    int count = 0;
    for (int i = 0; i < 256; ++i) count += exterior(ps[i * (n / 256)]);
    if (count > 160) return {};
    vector<int> ids;
    ids.reserve(n / 64 + 128);
    for (int i = 0; i < n; ++i) if (exterior(ps[i])) ids.push_back(i);
    return ids;
}

template<bool Keep, class T, class Get, class Point>
inline vector<T> build(const vector<IntPoint> &ps, Get get, Point point) {
    assert(ps.size() <= size_t(~0u >> 1));
    int n = int(ps.size());
    if (!n) return {};
    int l = 0, r = 0;
    for (int i = 1; i < n; ++i) {
        if (ps[i] < ps[l]) l = i;
        if (ps[r] < ps[i]) r = i;
    }
    if (l == r) return {get(l)};
#if defined(__GNUC__) || defined(__clang__)
    if (!Keep && n <= insertion_limit) {
        U bound = 0;
        constexpr U offset = 1ULL << 30;
        for (const auto &p : ps) bound |= (U(p.x) + offset) | (U(p.y) + offset);
        if (bound < 2 * offset) return tiny<cross_ll, T>(ps, l, r, get);
#if defined(__SIZEOF_INT128__)
        return tiny<turn, T>(ps, l, r, get);
#endif
    }
#endif
    int j = 0;
    while (j < n && !turn(ps[l], ps[r], ps[j])) ++j;
    if (!Keep && j == n) return {get(l), get(r)};
    bool upper = Keep && j < n && turn(ps[l], ps[r], ps[j]) < 0;
    I lo = ps[l].x;
    U range = U(ps[r].x) - U(lo);
    vector<int> ids;
    if (n >= 256 && j < n) ids = candidates<Keep>(ps, lo, range);
    if (!ids.empty()) n = int(ids.size());
    auto id = [&](int i) { return ids.empty() ? i : ids[i]; };
    bool forward = n > insertion_limit && is_sorted(ps.begin(), ps.end());
    bool backward = n > insertion_limit && !forward && is_sorted(ps.rbegin(), ps.rend());
    bool vertical = !range;
    if (vertical) {
        lo = ps[l].y;
        range = U(ps[r].y) - U(lo);
    }
    int shift = 0, width = 1;
    if (!forward && !backward && n > insertion_limit) {
        while ((range >> shift) >= U(min(n / 8, 32767))) ++shift;
        width = int(range >> shift) + 1;
    }
    vector<int> start(width * 2 + 1);
    vector<unsigned short> code(n);
    int count = 0;
    for (int i = 0; i < n; ++i) {
        const auto &p = ps[id(i)];
        int k = width == 1 ? 0 : int((U(vertical ? p.y : p.x) - U(lo)) >> shift);
        auto d = vertical ? 0 : turn(ps[l], ps[r], p);
        if (d > 0 || (upper && !d)) k = width * 2 - 1 - k;
        if (!d && (!Keep || p == ps[l] || p == ps[r])) k = width * 2;
        code[i] = k;
        ++start[k];
        count += k < width * 2;
    }
    vector<T> a(size_t(count) + 3);
    start[0] += 1;
    for (int i = 1; i < width * 2; ++i) start[i] += start[i - 1];
    start.back() = count + 1;
    for (int i = n - 1; i >= 0; --i) {
        int b = code[i];
        if (b < width * 2) a[--start[b] + (b >= width)] = get(id(i));
    }
    vector<T> tmp;
    size_t k = 1, stop = 2;
    a[0] = get(l);
    auto add = [&](T v) {
        if (point(a[k - 1]) == point(v)) {
            if constexpr (is_same_v<T, int>) a[k - 1] = min(a[k - 1], v);
            return;
        }
        while (k >= stop) {
            auto d = turn(point(a[k - 2]), point(a[k - 1]), point(v));
            if (Keep ? d >= 0 : d > 0) break;
            --k;
        }
        a[k++] = v;
    };
    for (int i = 0; i < width * 2; ++i) {
        if (i == width) {
            add(get(r));
            stop = k + 1;
        }
        int first = start[i] + (i >= width);
        int len = start[i + 1] - start[i];
        if (len <= 0) continue;
        if (len > 1 && !forward && !backward) {
            if (len > insertion_limit && int(tmp.size()) < len) tmp.resize(len);
            sort_points(a.data() + first, tmp.data(), len, point);
        }
        if ((i >= width) != backward) reverse(a.begin() + first, a.begin() + (first + len));
        for (int z = 0; z < len; ++z) add(a[first + z]);
    }
    add(get(l));
    a.resize(k - 1);
    return a;
}
}

template<bool keep_collinear = false>
inline vector<IntPoint> convex_hull(const vector<IntPoint> &points) {
    return convex_hull_detail::build<keep_collinear, IntPoint>(points,
        [&](int i) { return points[i]; },
        [](const IntPoint &p) -> const IntPoint& { return p; });
}

template<bool keep_collinear = false>
inline vector<int> convex_hull_indices(const vector<IntPoint> &points) {
    return convex_hull_detail::build<keep_collinear, int>(points,
        [](int i) { return i; },
        [&](int i) -> const IntPoint& { return points[i]; });
}

inline int contains_convex(const vector<IntPoint> &hull, IntPoint p) {
    assert(hull.size() <= size_t(~0u >> 1));
    int n = int(hull.size());
    if (n == 0) return 0;
    if (n == 1) return hull[0] == p ? 1 : 0;
    using convex_hull_detail::turn;
    auto between = [&](const IntPoint &a, const IntPoint &b) {
        return min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
               min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y);
    };
    if (n == 2) return turn(hull[0], hull[1], p) == 0 && between(hull[0], hull[1]);
    auto left = turn(hull[0], hull[1], p);
    auto right = turn(hull[0], hull[n - 1], p);
    if (left < 0 || right > 0) return 0;
    if (left == 0) return between(hull[0], hull[1]) ? 1 : 0;
    if (right == 0) return between(hull[0], hull[n - 1]) ? 1 : 0;
    int l = 1, r = n - 1;
    while (r - l > 1) {
        int m = l + (r - l) / 2;
        if (turn(hull[0], hull[m], p) >= 0) l = m;
        else r = m;
    }
    auto side = turn(hull[l], hull[r], p);
    return side < 0 ? 0 : side == 0 ? 1 : 2;
}

#endif

/**
 * @brief 凸包(Convex Hull)
 */
