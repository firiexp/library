#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_HULL_CPP

#include "../basic/int_point.cpp"

namespace convex_hull_detail {
constexpr int insertion_limit = 32;

template<class T, class Project>
void sort_points(T* ps, T* tmp, int n, Project point) {
    if (n <= insertion_limit) {
        for (int i = 1; i < n; ++i) {
            T v = ps[i];
            int j = i;
            while (j && point(v) < point(ps[j - 1])) {
                ps[j] = ps[j - 1];
                --j;
            }
            ps[j] = v;
        }
        return;
    }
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
    using U = unsigned long long;
    U range = U(hi) - U(lo);
    int shift = 0;
    while ((range >> shift) >= U(min(n / 4, 65536))) ++shift;
    auto bucket = [&](const T& v) { return int((U(point(v).*axis) - U(lo)) >> shift); };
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

template<bool keep_collinear, class T, class Project>
vector<T> build(vector<T> ps, Project point) {
    auto less = [&](const T& a, const T& b) { return point(a) < point(b); };
    vector<T> hull;
    if (ps.size() <= insertion_limit) {
        sort_points<T>(ps.data(), nullptr, ps.size(), point);
    } else if (!is_sorted(ps.begin(), ps.end(), less)) {
        if (adjacent_find(ps.begin(), ps.end(), [&](const T& a, const T& b) {
            return !less(b, a);
        }) == ps.end()) {
            reverse(ps.begin(), ps.end());
        } else {
            int recent[256] = {}, k = 0;
            for (const auto& v : ps) {
                const auto& p = point(v);
                auto h = (p.x * 31ULL + p.y) * 0x9e3779b97f4a7c15ULL >> 56;
                if (recent[h] && point(ps[recent[h] - 1]) == p) continue;
                ps[k++] = v;
                recent[h] = k;
            }
            ps.resize(k);
            hull.resize(2 * k);
            sort_points(ps.data(), hull.data(), k, point);
        }
    }
    ps.erase(unique(ps.begin(), ps.end(), [&](const T& a, const T& b) {
        return point(a) == point(b);
    }), ps.end());
    int n = ps.size();
    if (n <= 2) return ps;
    if (n == 3) {
        auto turn = cross_i128(point(ps[0]), point(ps[1]), point(ps[2]));
        if (turn < 0) swap(ps[1], ps[2]);
        if (!keep_collinear && !turn) ps.erase(ps.begin() + 1);
        return ps;
    }
    if (keep_collinear && all_of(ps.begin() + 1, ps.end(), [&](const T& p) {
        return cross_i128(point(ps.front()), point(ps.back()), point(p)) == 0;
    })) return ps;

    T local[2 * insertion_limit];
    if (n > insertion_limit) hull.resize(2 * n);
    T* ch = n <= insertion_limit ? local : hull.data();
    int k = 0;
    auto add = [&](const T& p, int start) {
        while (k >= start) {
            auto turn = cross_i128(point(ch[k - 2]), point(ch[k - 1]), point(p));
            if (keep_collinear ? turn >= 0 : turn > 0) break;
            --k;
        }
        ch[k++] = p;
    };
    for (const auto& p : ps) add(p, 2);
    int start = k + 1;
    for (int i = n - 2; i >= 0; --i) add(ps[i], start);
    if (n <= insertion_limit) {
        ps.resize(k - 1);
        copy_n(ch, k - 1, ps.begin());
        return ps;
    }
    hull.resize(k - 1);
    return hull;
}
}

template<bool keep_collinear = false>
vector<IntPoint> convex_hull(vector<IntPoint> ps) {
    return convex_hull_detail::build<keep_collinear>(move(ps), [](const IntPoint& p) -> const IntPoint& {
        return p;
    });
}

template<bool keep_collinear = false>
vector<int> convex_hull_indices(const vector<IntPoint>& points) {
    vector<int> ids(points.size());
    for (int i = 0; i < int(ids.size()); ++i) ids[i] = i;
    return convex_hull_detail::build<keep_collinear>(move(ids), [&](int i) -> const IntPoint& {
        return points[i];
    });
}

inline int contains_convex(const vector<IntPoint> &hull, IntPoint p) {
    int n = hull.size();
    if (n == 0) return 0;
    if (n == 1) return hull[0] == p ? 1 : 0;
    auto on_segment = [&](IntPoint a, IntPoint b) {
        return cross_i128(a, b, p) == 0 &&
               min(a.x, b.x) <= p.x && p.x <= max(a.x, b.x) &&
               min(a.y, b.y) <= p.y && p.y <= max(a.y, b.y);
    };
    if (n == 2) return on_segment(hull[0], hull[1]) ? 1 : 0;
    __int128 left = cross_i128(hull[0], hull[1], p);
    __int128 right = cross_i128(hull[0], hull[n - 1], p);
    if (left < 0 || right > 0) return 0;
    if (left == 0) return on_segment(hull[0], hull[1]) ? 1 : 0;
    if (right == 0) return on_segment(hull[0], hull[n - 1]) ? 1 : 0;
    int l = 1, r = n - 1;
    while (r - l > 1) {
        int m = l + (r - l) / 2;
        if (cross_i128(hull[0], hull[m], p) >= 0) l = m;
        else r = m;
    }
    __int128 side = cross_i128(hull[l], hull[r], p);
    return side < 0 ? 0 : side == 0 ? 1 : 2;
}

#endif

/**
 * @brief 凸包(Convex Hull)
 */
