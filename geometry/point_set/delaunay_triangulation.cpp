#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_DELAUNAY_TRIANGULATION_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_DELAUNAY_TRIANGULATION_CPP

#include "../basic/int_point.cpp"

struct DelaunayTriangulation {
    vector<pair<int, int>> edges;
    vector<array<int, 3>> triangles;
    vector<int> representative;
};

namespace delaunay_detail {
class Builder {
    struct Site {
        IntPoint point;
        long long lift;
        int id;
    };
    struct HalfEdge {
        int from, next, prev;
    };
    vector<Site> sites;
    vector<HalfEdge> edges;
    vector<int> free_edges;

    int from(int e) const { return edges[e].from; }
    int to(int e) const { return from(e ^ 1); }
    int next_left(int e) const { return edges[e ^ 1].prev; }

    long long turn(int a, int b, int c) const {
        return cross_ll(sites[a].point, sites[b].point, sites[c].point);
    }

    bool inside_circle(int a, int b, int c, int d) const {
        auto height = [&](int i) { return __int128(sites[i].lift - sites[d].lift); };
        return height(a) * turn(d, b, c) + height(b) * turn(d, c, a)
             + height(c) * turn(d, a, b) > 0;
    }

    int make_edge(int a, int b) {
        int e;
        if (free_edges.empty()) {
            e = edges.size();
            edges.resize(e + 2);
        } else {
            e = free_edges.back();
            free_edges.pop_back();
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
        free_edges.push_back(e & ~1);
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
            auto above = [&](int e) { return turn(to(base), from(base), to(e)) > 0; };
            int lc = edges[base ^ 1].next, rc = edges[base].prev;
            if (above(lc)) {
                int next = edges[lc].next;
                while (inside_circle(to(base), from(base), to(lc), to(next))) {
                    erase_edge(lc);
                    lc = next;
                    next = edges[lc].next;
                }
            }
            if (above(rc)) {
                int prev = edges[rc].prev;
                while (inside_circle(to(base), from(base), to(rc), to(prev))) {
                    erase_edge(rc);
                    rc = prev;
                    prev = edges[rc].prev;
                }
            }
            bool left_valid = above(lc), right_valid = above(rc);
            if (!left_valid && !right_valid) break;
            if (!left_valid || (right_valid && inside_circle(to(lc), from(lc), from(rc), to(rc)))) {
                base = connect(rc, base ^ 1);
            } else {
                base = connect(base ^ 1, lc ^ 1);
            }
        }
        return {left_outer, right_outer};
    }

public:
    DelaunayTriangulation run(const vector<IntPoint> &points) {
        DelaunayTriangulation result;
        vector<int> order(points.size());
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int a, int b) {
            return points[a] == points[b] ? a < b : points[a] < points[b];
        });
        result.representative.resize(points.size());
        for (int id : order) {
            auto p = points[id];
            if (sites.empty() || sites.back().point != p) {
                sites.push_back({p, p.x * p.x + p.y * p.y, id});
            }
            result.representative[id] = sites.back().id;
        }
        if (sites.size() < 2) return result;
        triangulate(0, sites.size());
        for (int e = 0; e < (int)edges.size(); ++e) {
            if (from(e) < 0) continue;
            int a = from(e), b = to(e);
            if (e % 2 == 0) result.edges.push_back(minmax(sites[a].id, sites[b].id));
            int next = next_left(e), c = to(next);
            if (a < b && a < c && next_left(next_left(next)) == e && turn(a, b, c) > 0) {
                result.triangles.push_back({sites[a].id, sites[b].id, sites[c].id});
            }
        }
        return result;
    }
};
}

inline DelaunayTriangulation delaunay_triangulation(const vector<IntPoint> &points) {
    return delaunay_detail::Builder().run(points);
}

#endif

/**
 * @brief 整数座標点群のドロネー三角形分割
 */
