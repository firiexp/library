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
#ifdef __SIZEOF_INT128__
using Word = uint64_t;
using Product = unsigned __int128;
#else
using Word = uint32_t;
using Product = uint64_t;
#endif
inline constexpr int width = numeric_limits<Word>::digits;
inline constexpr int blocks = 64 / width;

template<int N>
struct Integer {
    int sign;
    array<Word, N> digits;

    bool operator>(const Integer &b) const {
        if (sign != b.sign) return sign > b.sign;
        return sign < 0 ? digits < b.digits : digits > b.digits;
    }

    Integer<N * 2> operator*(const Integer &b) const {
        Integer<N * 2> res{};
        res.sign = sign * b.sign;
        for (int i = N - 1; i >= 0; --i) {
            Product carry = 0;
            for (int j = N - 1; j >= 0; --j) {
                Product x = Product(digits[i]) * b.digits[j] + carry + res.digits[i + j + 1];
                res.digits[i + j + 1] = Word(x);
                carry = x >> width;
            }
            res.digits[i] = Word(carry);
        }
        return res;
    }

    Integer<N + 1> operator+(const Integer &b) const {
        Integer<N + 1> res{};
        Product carry = 0;
        if (sign == b.sign) {
            res.sign = sign;
            for (int i = N - 1; i >= 0; --i) {
                carry += Product(digits[i]) + b.digits[i];
                res.digits[i + 1] = Word(carry);
                carry >>= width;
            }
            res.digits[0] = Word(carry);
        } else if (digits != b.digits) {
            auto u = this, v = &b;
            if (digits < b.digits) swap(u, v);
            res.sign = u->sign;
            for (int i = N - 1; i >= 0; --i) {
                Product x = Product(u->digits[i]) - v->digits[i] - carry;
                res.digits[i + 1] = Word(x);
                carry = x >> (2 * width - 1);
            }
        }
        return res;
    }

    Integer<N + 1> operator-(Integer b) const {
        b.sign = -b.sign;
        return *this + b;
    }
};

using Scalar = Integer<2 * blocks + 1>;

inline Integer<blocks> delta(long long a, long long b) {
    uint64_t d = a < b ? uint64_t(b) - uint64_t(a) : uint64_t(a) - uint64_t(b);
    Integer<blocks> res{};
    res.sign = (a > b) - (a < b);
    res.digits.back() = Word(d);
    if constexpr (blocks == 2) res.digits.front() = Word(d >> 32);
    return res;
}

inline bool narrow(const vector<IntPoint> &points) {
    if (points.empty()) return true;
    IntPoint lo = points[0], hi = lo;
    for (auto p : points) {
        lo.x = min(lo.x, p.x);
        hi.x = max(hi.x, p.x);
        lo.y = min(lo.y, p.y);
        hi.y = max(hi.y, p.y);
    }
    auto fits = [](long long l, long long h) {
        return uint64_t(h) - uint64_t(l) <= uint64_t(numeric_limits<int>::max());
    };
    return fits(lo.x, hi.x) && fits(lo.y, hi.y);
}

template<bool wide>
class Builder {
    using Coord = conditional_t<wide, long long, int>;
    struct Site {
        Coord x, y;
        int id;
    };
    struct Angle {
        conditional_t<wide, Scalar, long long> area, dot;
        bool positive() const {
            if constexpr (wide) return area.sign > 0;
            else return area > 0;
        }
        bool contains(const Angle &p) const {
            if constexpr (wide) return dot * p.area > p.dot * area;
#ifdef __SIZEOF_INT128__
            else return __int128(dot) * p.area > __int128(p.dot) * area;
#else
            else return delta(dot, 0) * delta(p.area, 0) > delta(p.dot, 0) * delta(area, 0);
#endif
        }
    };
    struct HalfEdge {
        int from, next, prev;
    };
    vector<Site> sites;
    unique_ptr<HalfEdge[]> edges;
    int first_free = -1, active = 0, used = 0;

    int from(int e) const { return edges[e].from; }
    int to(int e) const { return from(e ^ 1); }
    int next_left(int e) const { return edges[e ^ 1].prev; }

    long long turn(int a, int b, int c) const {
        if constexpr (wide) return angle(a, b, c).area.sign;
        long long x = (long long)sites[b].x - sites[a].x;
        long long y = (long long)sites[b].y - sites[a].y;
        return x * ((long long)sites[c].y - sites[a].y) - y * ((long long)sites[c].x - sites[a].x);
    }

    Angle angle(int a, int b, int c) const {
        auto diff = [](Coord a, Coord b) {
            if constexpr (wide) return delta(a, b);
            else return (long long)a - b;
        };
        auto x = diff(sites[c].x, sites[a].x), y = diff(sites[c].y, sites[a].y);
        auto u = diff(sites[c].x, sites[b].x), v = diff(sites[c].y, sites[b].y);
        return {x * v - y * u, x * u + y * v};
    }

    int allocate() {
        int e;
        ++active;
        if (first_free == -1) {
            assert(used < int(6 * sites.size()));
            e = used;
            used += 2;
        } else {
            e = first_free;
            first_free = edges[e].next;
        }
        return e;
    }

    void insert(int e, int after) {
        int next = edges[after].next;
        edges[e] = {from(after), next, after};
        edges[after].next = edges[next].prev = e;
    }

    int connect(int a, int b) {
        int e = allocate();
        insert(e, next_left(a));
        insert(e ^ 1, b);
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
            int a = allocate();
            if (r - l == 2) {
                edges[a] = {l, a, a};
                edges[a + 1] = {l + 1, a + 1, a + 1};
                return {a, a + 1};
            }
            int b = allocate();
            edges[a + 1] = {l + 1, b, b};
            edges[b] = {l + 1, a + 1, a + 1};
            auto side = turn(l, l + 1, l + 2);
            if (side == 0) {
                edges[a] = {l, a, a};
                edges[b + 1] = {l + 2, b + 1, b + 1};
                return {a, b + 1};
            }
            int c = allocate();
            edges[a] = {l, c + 1, c + 1};
            edges[c + 1] = {l, a, a};
            edges[b + 1] = {l + 2, c, c};
            edges[c] = {l + 2, b + 1, b + 1};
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
            if (u.positive()) {
                while (true) {
                    int next = edges[lc].next;
                    auto w = angle(a, b, to(next));
                    if (!u.contains(w)) break;
                    erase_edge(lc);
                    lc = next;
                    u = w;
                }
            }
            if (v.positive()) {
                while (true) {
                    int prev = edges[rc].prev;
                    auto w = angle(a, b, to(prev));
                    if (!v.contains(w)) break;
                    erase_edge(rc);
                    rc = prev;
                    v = w;
                }
            }
            if (!u.positive() && !v.positive()) break;
            if (!u.positive() || (v.positive() && u.contains(v))) {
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
        assert(points.size() <= numeric_limits<int>::max());
        if (points.empty()) return result;
        sites.reserve(points.size());
        auto coord = [](long long x, long long o) {
            if constexpr (wide) return x;
            else return int(x - o);
        };
        result.representative.resize(points.size());
        auto add = [&](int id) {
            auto p = points[id];
            Coord x = coord(p.x, points[0].x), y = coord(p.y, points[0].y);
            if (sites.empty() || sites.back().x != x || sites.back().y != y) {
                sites.push_back({x, y, id});
            }
            result.representative[id] = sites.back().id;
        };
        if (is_sorted(points.begin(), points.end())) {
            for (int i = 0; i < (int)points.size(); ++i) add(i);
        } else if (wide || points.size() < 1024) {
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
            for (int i = 0; i < (int)points.size(); ++i) order[i] = key(coord(points[i].y, points[0].y), i);
            packed_radix_detail::sort_by_high_word(order, buf);
            for (auto &v : order) v = key(coord(points[unsigned(v)].x, points[0].x), unsigned(v));
            packed_radix_detail::sort_by_high_word(order, buf);
            for (auto v : order) add(unsigned(v));
        }
        if (sites.size() < 2) return result;
        int n = sites.size(), k = 2;
        while (k < n && turn(0, 1, k) == 0) ++k;
        if (k == n) {
            result.edges.resize(n - 1);
            for (int i = 1; i < n; ++i) result.edges[i - 1] = minmax(sites[i - 1].id, sites[i].id);
            return result;
        }
        assert(sites.size() <= numeric_limits<int>::max() / 6);
        edges.reset(new HalfEdge[6 * sites.size()]);
        triangulate(0, n);
        result.edges.resize(active);
        int count = 0;
        if (with_triangles) result.triangles.reserve(active + 1 - sites.size());
        for (int e = 0; e < used; e += 2) {
            if (from(e) < 0) continue;
            int a = from(e), b = to(e);
            result.edges[count++] = minmax(sites[a].id, sites[b].id);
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
    if (delaunay_detail::narrow(points)) return delaunay_detail::Builder<false>().run(points, with_triangles);
    return delaunay_detail::Builder<true>().run(points, with_triangles);
}

#endif

/**
 * @brief 整数座標点群のドロネー三角形分割
 */
