#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP

#include "../basic/int_point.cpp"

namespace convex_layers_detail {

inline auto determinant(long long ax, long long ay, long long bx, long long by) {
#ifdef __SIZEOF_INT128__
    return __int128(ax) * by - __int128(ay) * bx;
#else
    using U = unsigned long long;
    auto mul = [](long long a, long long b) {
        U x = a < 0 ? -U(a) : U(a), y = b < 0 ? -U(b) : U(b);
        U xl = x & 0xffffffff, yl = y & 0xffffffff, xh = x >> 32, yh = y >> 32;
        U mid = (xl * yl >> 32) + xh * yl;
        U hi = xh * yh + (mid >> 32) + (((mid & 0xffffffff) + xl * yh) >> 32);
        U lo = x * y;
        if ((a < 0) != (b < 0)) {
            lo = -lo;
            hi = -hi - (lo != 0);
        }
        return pair<U, U>{hi ^ (1ULL << 63), lo};
    };
    auto l = mul(ax, by), r = mul(ay, bx);
    return int(r < l) - int(l < r);
#endif
}

struct Neighbors {
    int prev = -1, next = -1;
};

template<class T>
struct Point {
    T x, y;
    Neighbors link[2]{};
};

template<class T>
inline auto turn(const Point<T> &a, const Point<T> &b, const Point<T> &p) {
    long long dx = b.x - a.x, dy = b.y - a.y;
    if constexpr (numeric_limits<T>::is_bounded && numeric_limits<T>::digits <= 31)
        return dx * (p.y - a.y) - dy * (p.x - a.x);
    else return determinant(dx, dy, p.x - a.x, p.y - a.y);
}

template<class T>
class HullTree {
    struct Bridge {
        int a, b, left_next, right_prev;
    };

    struct Node {
        int left, right, first, last;
        Bridge edge[2];
    };

    static constexpr int width = 8;
    vector<Point<T>> &points;
    vector<Node> tree;
    vector<int> layer;
    int blocks;

    int leaf(int j) {
        int k = j + blocks;
        Node &v = tree[k];
        int l = j * width, r = l + min(width, int(points.size()) - l);
        int ids[width], n = 0;
        for (int i = l; i < r; ++i) {
            ids[n] = i;
            n += !layer[i];
        }
        if (!n) return 0;
        v.first = ids[0];
        v.last = ids[n - 1];
        points[v.first].link[0] = points[v.first].link[1] = {};
        for (int t = 1; t < n; ++t) {
            int i = ids[t];
            for (int s = 0; s < 2; ++s) {
                int a = ids[t - 1];
                while (outside(a, i, points[a].link[s].prev, s, true)) a = points[a].link[s].prev;
                points[a].link[s].next = i;
                points[i].link[s] = {a, -1};
            }
        }
        return k;
    }

    bool outside(int a, int b, int p, int side, bool strict) const {
        if (p < 0) return false;
        auto d = turn(points[a], points[b], points[p]);
        return side ? d >= int(strict) : d <= -int(strict);
    }

    void retreat(int &a, int &b, int side) const {
        while (true) {
            if (outside(a, b, points[a].link[side].prev, side, true)) a = points[a].link[side].prev;
            else if (outside(a, b, points[b].link[side].next, side, true)) b = points[b].link[side].next;
            else return;
        }
    }

    void advance(int &a, int &b, int side) const {
        for (;;) {
            bool left = outside(a, b, points[a].link[side].next, side, false);
            bool right = outside(a, b, points[b].link[side].prev, side, false);
            if (!left && !right) return;
            if (left) a = points[a].link[side].next;
            if (right) b = points[b].link[side].prev;
            retreat(a, b, side);
        }
    }

    void join(Bridge &e, int a, int b, int side) {
        e = {a, b, points[a].link[side].next, points[b].link[side].prev};
        points[a].link[side].next = b;
        points[b].link[side].prev = a;
    }

    int build(int l, int r) {
        if (r - l == 1) return leaf(l);
        int m = l + (r - l) / 2;
        Node &v = tree[m];
        v.left = build(l, m);
        v.right = build(m, r);
        v.first = tree[v.left].first;
        v.last = tree[v.right].last;
        for (int s = 0; s < 2; ++s) {
            int a = tree[v.left].last, b = tree[v.right].first;
            retreat(a, b, s);
            join(v.edge[s], a, b, s);
        }
        return m;
    }

    int peel(int m, const int *&p) {
        Node &v = tree[m];
        if (m >= blocks) {
            while (*p <= v.last) ++p;
            return leaf(m - blocks);
        }
        int a[2], b[2];
        for (int s = 0; s < 2; ++s) {
            const Bridge &e = v.edge[s];
            points[e.a].link[s].next = e.left_next;
            points[e.b].link[s].prev = e.right_prev;
            a[s] = e.a;
            b[s] = e.b;
            while (a[s] != -1 && layer[a[s]]) a[s] = points[a[s]].link[s].prev;
            while (b[s] != -1 && layer[b[s]]) b[s] = points[b[s]].link[s].next;
        }

        if (*p < m * width) v.left = peel(v.left, p);
        if (*p <= v.last) v.right = peel(v.right, p);
        if (!v.left) return v.right;
        if (!v.right) return v.left;
        v.first = tree[v.left].first;
        v.last = tree[v.right].last;

        for (int s = 0; s < 2; ++s) {
            Bridge &e = v.edge[s];
            if (a[s] != e.a || b[s] != e.b) {
                if (a[s] == -1) a[s] = v.first;
                if (b[s] == -1) b[s] = v.last;
                advance(a[s], b[s], s);
            }
            join(e, a[s], b[s], s);
        }
        return m;
    }

public:
    explicit HullTree(vector<Point<T>> &points)
        : points(points), layer(points.size()), blocks(1 + (int(points.size()) - 1) / width) {
        tree.resize(2 * blocks);
    }

    vector<int> run(vector<int> &boundary) {
        int root = build(0, blocks);
        int left = layer.size();
        for (int depth = 1; root; ++depth) {
            boundary.clear();
            int a = tree[root].first, b = a;
            while (a != -1) {
                int p = min(a, b);
                layer[p] = depth;
                boundary.push_back(p);
                if (a == p) a = points[a].link[0].next;
                if (b == p) b = points[b].link[1].next;
            }
            left -= int(boundary.size());
            if (!left) break;
            boundary.push_back(points.size());
            const int *p = boundary.data();
            root = peel(root, p);
        }
        return std::move(layer);
    }
};

template<class T>
inline vector<int> decompose(const vector<IntPoint> &points, IntPoint lo, IntPoint hi) {
    int n = points.size();
    int j = 1;
    while (j < n && points[j] == points[0]) ++j;
    if (j == n) return vector<int>(n, 1);
    auto point = [&](int i) { return Point<T>{T(points[i].x - lo.x), T(points[i].y - lo.y)}; };
    int t = j + 1;
    while (t < n && !turn(point(0), point(j), point(t))) ++t;
    if (t == n) return vector<int>(n, 1);
    vector<int> order(n);
    auto less = [&](int a, int b) { return points[a] < points[b]; };
    if (n < 256 || is_sorted(points.begin(), points.end())) {
        for (int i = 0; i < n; ++i) order[i] = i;
        if (n < 256) sort(order.begin(), order.end(), less);
    } else {
        long long span = hi.x - lo.x;
        int shift = 0;
        while ((span >> shift) >= min(n, 131072)) ++shift;
        auto bucket = [&](int i) { return int((points[i].x - lo.x) >> shift); };
        vector<int> off((span >> shift) + 2);
        for (int i = 0; i < n; ++i) ++off[bucket(i) + 1];
        for (int i = 1; i < int(off.size()); ++i) off[i] += off[i - 1];
        for (int i = 0; i < n; ++i) order[off[bucket(i)]++] = i;
        int l = 0;
        for (int r : off) {
            if (r > l + 1) sort(order.begin() + l, order.begin() + r, less);
            l = r;
        }
    }
    vector<int> result(n);
    vector<Point<T>> sorted;
    sorted.reserve(n);
    for (int i = 0; i < n;) {
        const auto &p = points[order[i]];
        int group = sorted.size();
        sorted.push_back(point(order[i]));
        do {
            result[order[i++]] = group;
        } while (i < n && points[order[i]] == p);
    }
    auto layer = HullTree<T>(sorted).run(order);
    for (int &p : result) p = layer[p];
    return result;
}

}

inline vector<int> convex_layers(const vector<IntPoint> &points) {
    if (points.empty()) return {};
    assert(points.size() <= size_t(numeric_limits<int>::max()));
    IntPoint lo = points[0], hi = lo;
    for (auto p : points) {
        lo.x = min(lo.x, p.x);
        hi.x = max(hi.x, p.x);
        lo.y = min(lo.y, p.y);
        hi.y = max(hi.y, p.y);
    }
    [[maybe_unused]] constexpr long long bound = 1000000000000000000LL;
    assert(-bound <= lo.x && hi.x <= bound && -bound <= lo.y && hi.y <= bound);
    constexpr int limit = numeric_limits<int>::max();
    if (hi.x - lo.x <= limit && hi.y - lo.y <= limit)
        return convex_layers_detail::decompose<int>(points, lo, hi);
    return convex_layers_detail::decompose<long long>(points, lo, hi);
}

#endif

/**
 * @brief 整数点集合の凸包層分解
 */
