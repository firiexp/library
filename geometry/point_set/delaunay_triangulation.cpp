#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_DELAUNAY_TRIANGULATION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_DELAUNAY_TRIANGULATION_CPP

#include "../basic/int_point.cpp"
#include "../../util/internal/packed_radix.cpp"

struct DelaunayTriangulation {
    vector<pair<int, int>> edges;
    vector<array<int, 3>> triangles;
    vector<int> representative;
};

namespace delaunay_detail {
class Builder {
    struct Site {
        int x, y, id;
    };
    struct Angle {
        long long area, dot;
        bool contains(const Angle &p) const {
            return __int128(dot) * p.area > __int128(p.dot) * area;
        }
    };
    struct HalfEdge {
        int from, next, prev;
    };
    vector<Site> sites;
    vector<HalfEdge> edges;
    int first_free = -1, active = 0;

    int from(int e) const { return edges[e].from; }
    int to(int e) const { return from(e ^ 1); }
    int next_left(int e) const { return edges[e ^ 1].prev; }

    long long turn(int a, int b, int c) const {
        long long x = (long long)sites[b].x - sites[a].x;
        long long y = (long long)sites[b].y - sites[a].y;
        return x * ((long long)sites[c].y - sites[a].y) - y * ((long long)sites[c].x - sites[a].x);
    }

    Angle angle(int a, int b, int c) const {
        long long x = (long long)sites[c].x - sites[a].x;
        long long y = (long long)sites[c].y - sites[a].y;
        long long u = (long long)sites[c].x - sites[b].x;
        long long v = (long long)sites[c].y - sites[b].y;
        return {x * v - y * u, x * u + y * v};
    }

    int make_edge(int a, int b) {
        int e;
        ++active;
        if (first_free == -1) {
            e = edges.size();
            edges.resize(e + 2);
        } else {
            e = first_free;
            first_free = edges[e].next;
        }
        edges[e] = {a, e, e};
        edges[e ^ 1] = {b, e ^ 1, e ^ 1};
        return e;
    }

    void splice(int a, int b) {
        swap(edges[a].next, edges[b].next);
        edges[edges[a].next].prev = a;
        edges[edges[b].next].prev = b;
    }

    int connect(int a, int b) {
        int e = make_edge(to(a), from(b));
        splice(e, next_left(a));
        splice(e ^ 1, b);
        return e;
    }

    void erase_edge(int e) {
        for (int i : {e, e ^ 1}) {
            edges[edges[i].prev].next = edges[i].next;
            edges[edges[i].next].prev = edges[i].prev;
            edges[i].from = -1;
        }
        --active;
        e &= ~1;
        edges[e].next = first_free;
        first_free = e;
    }

    pair<int, int> triangulate(int l, int r) {
        if (r - l <= 3) {
            int a = make_edge(l, l + 1);
            if (r - l == 2) return {a, a ^ 1};
            int b = make_edge(l + 1, l + 2);
            splice(a ^ 1, b);
            auto side = turn(l, l + 1, l + 2);
            if (side == 0) return {a, b ^ 1};
            int c = connect(b, a);
            if (side > 0) return {a, b ^ 1};
            return {c ^ 1, c};
        }
        int mid = l + (r - l) / 2;
        auto [left_outer, left] = triangulate(l, mid);
        auto [right, right_outer] = triangulate(mid, r);
        while (true) {
            if (turn(from(left), to(left), from(right)) > 0) left = next_left(left);
            else if (turn(from(right), to(right), from(left)) < 0) right = edges[right ^ 1].next;
            else break;
        }
        int base = connect(right ^ 1, left);
        if (from(left) == from(left_outer)) left_outer = base ^ 1;
        if (from(right) == from(right_outer)) right_outer = base;
        while (true) {
            int a = to(base), b = from(base);
            int lc = edges[base ^ 1].next, rc = edges[base].prev;
            auto u = angle(a, b, to(lc)), v = angle(a, b, to(rc));
            if (u.area > 0) {
                while (true) {
                    int next = edges[lc].next;
                    auto w = angle(a, b, to(next));
                    if (!u.contains(w)) break;
                    erase_edge(lc);
                    lc = next;
                    u = w;
                }
            }
            if (v.area > 0) {
                while (true) {
                    int prev = edges[rc].prev;
                    auto w = angle(a, b, to(prev));
                    if (!v.contains(w)) break;
                    erase_edge(rc);
                    rc = prev;
                    v = w;
                }
            }
            if (u.area <= 0 && v.area <= 0) break;
            if (u.area <= 0 || (v.area > 0 && u.contains(v))) {
                base = connect(rc, base ^ 1);
            } else {
                base = connect(base ^ 1, lc ^ 1);
            }
        }
        return {left_outer, right_outer};
    }

public:
    DelaunayTriangulation run(const vector<IntPoint> &points, bool with_triangles) {
        DelaunayTriangulation result;
        result.representative.resize(points.size());
        auto add = [&](int id) {
            auto p = points[id];
            if (sites.empty() || sites.back().x != p.x || sites.back().y != p.y) {
                sites.push_back({int(p.x), int(p.y), id});
            }
            result.representative[id] = sites.back().id;
        };
        if (is_sorted(points.begin(), points.end())) {
            for (int i = 0; i < (int)points.size(); ++i) add(i);
        } else if (points.size() < 1024) {
            vector<int> order(points.size());
            iota(order.begin(), order.end(), 0);
            sort(order.begin(), order.end(), [&](int a, int b) {
                return points[a] == points[b] ? a < b : points[a] < points[b];
            });
            for (int id : order) add(id);
        } else {
            vector<uint64_t> order(points.size()), buf;
            auto key = [](long long x, unsigned id) {
                return (uint64_t(uint32_t(int(x)) ^ (1u << 31)) << 32) | id;
            };
            for (int i = 0; i < (int)points.size(); ++i) order[i] = key(points[i].y, i);
            packed_radix_detail::sort_by_high_word(order, buf);
            for (auto &v : order) v = key(points[unsigned(v)].x, unsigned(v));
            packed_radix_detail::sort_by_high_word(order, buf);
            for (auto v : order) add(unsigned(v));
        }
        if (sites.size() < 2) return result;
        int n = sites.size(), k = 2;
        while (k < n && turn(0, 1, k) == 0) ++k;
        edges.reserve(k == n ? 2 * (sites.size() - 1) : 6 * sites.size());
        triangulate(0, n);
        result.edges.reserve(active);
        if (with_triangles) result.triangles.reserve(active + 1 - sites.size());
        for (int e = 0; e < (int)edges.size(); e += 2) {
            if (from(e) < 0) continue;
            int a = from(e), b = to(e);
            result.edges.push_back(minmax(sites[a].id, sites[b].id));
            if (!with_triangles) continue;
            int side = e + (a > b);
            if (a > b) swap(a, b);
            int next = next_left(side), c = to(next);
            if (a < c && next_left(next_left(next)) == side && turn(a, b, c) > 0) {
                result.triangles.push_back({sites[a].id, sites[b].id, sites[c].id});
            }
        }
        return result;
    }
};
}

inline DelaunayTriangulation delaunay_triangulation(const vector<IntPoint> &points, bool with_triangles = true) {
    return delaunay_detail::Builder().run(points, with_triangles);
}

#endif

/**
 * @brief 整数座標点群のドロネー三角形分割
 */
