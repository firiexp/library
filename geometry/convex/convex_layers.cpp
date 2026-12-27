#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP

#include "../basic/int_point.cpp"

namespace convex_layers_detail {

class HullTree {
    struct Neighbors {
        int prev = -1, next = -1;
    };

    struct Bridge {
        int a, b, left_next, right_prev;
    };

    struct Node {
        int left, right, first, last;
        Bridge edge[2];
    };

    const vector<IntPoint> &points;
    vector<Node> tree;
    vector<Neighbors> hull[2];
    vector<int> layer;

    int first(int k) const { return k < 0 ? -k - 1 : tree[k].first; }
    int last(int k) const { return k < 0 ? -k - 1 : tree[k].last; }

    bool outside(int a, int b, int p, int side, bool strict) const {
        if (p < 0) return false;
        auto turn = cross_i128(points[a], points[b], points[p]);
        if (turn == 0) return !strict;
        return side == 0 ? turn < 0 : turn > 0;
    }

    void retreat(int &a, int &b, int side) const {
        const auto &adj = hull[side];
        while (true) {
            if (outside(a, b, adj[a].prev, side, true)) a = adj[a].prev;
            else if (outside(a, b, adj[b].next, side, true)) b = adj[b].next;
            else return;
        }
    }

    void advance(int &a, int &b, int side) const {
        const auto &adj = hull[side];
        for (;;) {
            bool left = outside(a, b, adj[a].next, side, false);
            bool right = outside(a, b, adj[b].prev, side, false);
            if (!left && !right) return;
            if (left) a = adj[a].next;
            if (right) b = adj[b].prev;
            retreat(a, b, side);
        }
    }

    void join(Bridge &e, int a, int b, int side) {
        auto &adj = hull[side];
        e = {a, b, adj[a].next, adj[b].prev};
        adj[a].next = b;
        adj[b].prev = a;
    }

    int build(int l, int r) {
        if (r - l == 1) return -l - 1;
        int m = l + (r - l) / 2;
        Node &v = tree[m];
        v.left = build(l, m);
        v.right = build(m, r);
        v.first = l;
        v.last = r - 1;
        for (int s = 0; s < 2; ++s) {
            int a = m - 1, b = m;
            retreat(a, b, s);
            join(v.edge[s], a, b, s);
        }
        return m;
    }

    int peel(int m, const int *&p) {
        if (m < 0) {
            ++p;
            return 0;
        }
        Node &v = tree[m];
        int a[2], b[2];
        for (int s = 0; s < 2; ++s) {
            const Bridge &e = v.edge[s];
            auto &adj = hull[s];
            adj[e.a].next = e.left_next;
            adj[e.b].prev = e.right_prev;
            a[s] = e.a;
            b[s] = e.b;
            while (a[s] != -1 && layer[a[s]]) a[s] = adj[a[s]].prev;
            while (b[s] != -1 && layer[b[s]]) b[s] = adj[b[s]].next;
        }

        if (*p < m) v.left = peel(v.left, p);
        if (*p <= v.last) v.right = peel(v.right, p);
        if (!v.left) return v.right;
        if (!v.right) return v.left;
        v.first = first(v.left);
        v.last = last(v.right);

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
    explicit HullTree(const vector<IntPoint> &points)
        : points(points), tree(points.size()), layer(points.size()) {
        for (auto &adj : hull) adj.resize(points.size());
    }

    vector<int> run() {
        int root = build(0, points.size());
        vector<int> boundary;
        for (int depth = 1; root; ++depth) {
            boundary.clear();
            int a = first(root), b = a;
            while (a != -1) {
                int p = min(a, b);
                layer[p] = depth;
                boundary.push_back(p);
                if (a == p) a = hull[0][a].next;
                if (b == p) b = hull[1][b].next;
            }
            boundary.push_back(points.size());
            const int *p = boundary.data();
            root = peel(root, p);
        }
        return std::move(layer);
    }
};

}

inline vector<int> convex_layers(const vector<IntPoint> &points) {
    int n = points.size();
    if (n == 0) return {};
    vector<int> order(n), result(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    sort(order.begin(), order.end(), [&](int a, int b) { return points[a] < points[b]; });
    vector<IntPoint> sorted;
    for (int i = 0; i < n;) {
        const auto &point = points[order[i]];
        int group = sorted.size();
        sorted.push_back(point);
        do {
            result[order[i++]] = group;
        } while (i < n && points[order[i]] == point);
    }

    auto layer = convex_layers_detail::HullTree(sorted).run();
    for (int &p : result) p = layer[p];
    return result;
}

#endif

/**
 * @brief 整数点集合の凸包層分解
 */
