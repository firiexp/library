#ifndef FIRIEXP_LIBRARY_GEOMETRY_POLYGON_DUALGRAPH_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POLYGON_DUALGRAPH_CPP

#include "../internal/real_plane.cpp"

class DualGraph {
    struct P {
        int to, nxt = 0, id, id2 = 0, rev = 0;
        P(int to, int id) : to(to), id(id) {}
    };

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    static bool precise(Point o, Point a, Point b) {
        if (a.y == b.y) return a.y > o.y ? a.x > b.x : a.x < b.x;
        if (a.x == b.x) return a.x > o.x ? a.y < b.y : a.y > b.y;
        using D = std::numeric_limits<double>;
        constexpr int bits = 18, bias = D::digits - D::min_exponent;
        static_assert(D::radix == 2 && D::digits <= 3 * bits);
        constexpr long long base = 1LL << bits;
        constexpr int n = 2 * (D::max_exponent + bias) / bits + 5;
        long long sum[n]{};
        int hi = 0, lo = n;
        auto add = [&](double x, double y) {
            if (!x || !y) return;
            int u, v;
            long long p = std::ldexp(std::frexp(x, &u), D::digits);
            long long q = std::ldexp(std::frexp(y, &v), D::digits);
            int shift = u + v + 2 * bias;
            lo = std::min(lo, shift / bits);
            hi = std::max(hi, shift / bits + 4);
            long long scale = 1LL << (shift % bits);
            for (int i = shift / bits; p; ++i, p /= base) {
                long long t = (p % base) * scale;
                int j = i;
                for (long long k = q; k; k /= base) sum[j++] += t * (k % base);
            }
        };
        for (int i = 0; i < 3; ++i) {
            add(a.x, b.y);
            add(-a.y, b.x);
            Point c = o;
            o = a;
            a = b;
            b = c;
        }
        long long value = 0;
        for (int i = hi; i >= lo; --i) {
            if (std::abs(value) >= 64 * base * base) break;
            value = value * base + sum[i];
        }
        return value > 0;
    }

    static constexpr double tolerance = 8 * std::numeric_limits<double>::epsilon();

    static bool before(Point o, Point a, Point b) {
        Point p = a - o, q = b - o;
        bool neg = std::signbit(p.y);
        if (neg != std::signbit(q.y)) return neg;
        if (p.y == 0) {
            if (q.y == 0) return neg ? p.x < q.x : p.x > q.x;
            return (p.x < 0) == neg;
        }
        if (q.y == 0) return (q.x < 0) != neg;
        if (!p.x || !q.x || std::signbit(p.x) != std::signbit(q.x)) return neg ? p.x < q.x : p.x > q.x;
        double l = p.x * q.y, r = p.y * q.x;
        double size = std::abs(l) + std::abs(r);
        if (std::isfinite(size) && std::abs(l - r) > size * tolerance + std::numeric_limits<double>::min())
            return l > r;
        return precise(o, a, b);
    }

    struct Ray { double key; int to, id; };
    int built_edges = 0;

    static double key(Point o, Point a) {
        Point p = a - o;
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) p = a * 0.5 - o * 0.5;
        double x = std::abs(p.x), y = std::abs(p.y);
        double t = x < y ? 2 - p.x / y : (p.x < 0 ? 4 - y / x : y / x);
        return std::copysign(t, a.y - o.y);
    }

public:
    int n, m;
    Polygon v;
    vector<vector<P>> G_;
    vector<vector<int>> G;
    vector<Polygon> A;

    DualGraph(Polygon points) : n(points.size()), m(0), v(std::move(points)), G_(n) {
#ifndef NDEBUG
        for (auto p : v) assert(std::isfinite(p.x) && std::isfinite(p.y));
#endif
    }

    void add_point(Point p) {
        assert(std::isfinite(p.x) && std::isfinite(p.y));
        v.emplace_back(p);
        G_.emplace_back();
        ++n;
    }

    void add_edge(int a, int b) {
        assert(0 <= a && a < n && 0 <= b && b < n && a != b);
        assert(v[a].x != v[b].x || v[a].y != v[b].y);
        G_[a].emplace_back(b, m);
        G_[b].emplace_back(a, m);
        ++m;
    }

    void build() {
        assert(int(v.size()) == n && int(G_.size()) == n);
#ifndef NDEBUG
        for (auto p : v) assert(std::isfinite(p.x) && std::isfinite(p.y));
#endif
        if (!m) {
            A.clear();
            G.clear();
            return;
        }
        build_faces();
    }

private:
    int sort_edges(vector<pair<int, int>> &sides) {
        vector<Ray> rays;
        int active = 0;
        for (int i = 0; i < n; ++i) {
            auto &adj = G_[i];
            int d = adj.size();
            if (!d) continue;
            ++active;
            if (d >= 32) {
                rays.clear();
                rays.reserve(d);
                for (auto &e : adj) rays.push_back({key(v[i], v[e.to]), e.to, e.id});
                auto cmp = [&](const Ray &a, const Ray &b) {
                    if (std::abs(a.key - b.key) > 4 * tolerance) return a.key < b.key;
                    return before(v[i], v[a.to], v[b.to]);
                };
                if (!is_sorted(rays.begin(), rays.end(), cmp)) sort(rays.begin(), rays.end(), cmp);
                for (int j = 0; j < d; ++j) adj[j] = P(rays[j].to, rays[j].id);
            } else {
                for (int j = 1; j < d; ++j) {
                    P e = adj[j];
                    int k = j;
                    while (k && before(v[i], v[e.to], v[adj[k - 1].to])) {
                        adj[k] = adj[k - 1];
                        --k;
                    }
                    adj[k] = e;
                }
            }
            for (int j = 0; j < d; ++j) {
                auto &e = adj[j];
                e.nxt = j + 1 == d ? 0 : j + 1;
                e.id2 = 0;
                if (i < e.to) {
                    sides[e.id].first = j;
                } else {
                    e.rev = sides[e.id].first;
                    G_[e.to][e.rev].rev = j;
                }
            }
        }
        return active;
    }

    void build_faces() {
        vector<pair<int, int>> sides(m);
        int active = sort_edges(sides);
        if (built_edges != m) {
            A.clear();
            G.clear();
            built_edges = m;
        }
        int estimate = max(1, m - active + 2);
        A.reserve(estimate);
        G.reserve(estimate);
        size_t avg = size_t(m) * 2 / estimate;
        int f = 0;
        for (int i = 0; i < n; ++i) {
            for (auto &first : G_[i]) {
                if (first.id2) continue;
                if (f == int(A.size())) {
                    A.emplace_back();
                    G.emplace_back();
                }
                auto &boundary = A[f];
                boundary.clear();
                if (f < estimate) boundary.reserve(avg);
                else boundary.reserve(A[f - 1].size());
                int from = i;
                P *e = &first;
                do {
                    boundary.emplace_back(v[from]);
                    e->id2 = f + 1;
                    auto &s = sides[e->id];
                    (from < e->to ? s.first : s.second) = f;
                    from = e->to;
                    auto &adj = G_[from];
                    e = &adj[adj[e->rev].nxt];
                } while (e != &first);
                G[f].clear();
                G[f].reserve(boundary.size());
                ++f;
            }
        }
        A.resize(f);
        G.resize(f);
        for (auto [l, r] : sides) {
            G[l].emplace_back(r);
            G[r].emplace_back(l);
        }
    }
};

#endif

/**
 * @brief 双対グラフ(Dual Graph)
 */
