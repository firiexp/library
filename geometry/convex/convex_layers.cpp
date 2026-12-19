#ifndef FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_CONVEX_CONVEX_LAYERS_CPP

#include "../basic/int_point.cpp"

namespace convex_layers_detail {

class Chain {
    struct Node {
        int child[2], bridge[2], split;
    };

    const vector<IntPoint> &points;
    bool upper;
    vector<Node> nodes;
    int root;

    bool above(int a, int b, int p) const {
        auto turn = cross_i128(points[a], points[b], points[p]);
        return upper ? turn > 0 : turn < 0;
    }

    int tangent(int k, int p, int side) const {
        while (nodes[k].child[0] != -1) {
            const Node &v = nodes[k];
            k = v.child[above(v.bridge[0], v.bridge[1], p) ? side : 1 - side];
        }
        return nodes[k].bridge[0];
    }

    int neighbor(int k, int p, int direction) const {
        while (nodes[k].child[0] != -1) {
            const Node &v = nodes[k];
            if (p == v.bridge[1 - direction]) return v.bridge[direction];
            k = v.child[p >= v.split];
        }
        return -1;
    }

    void repair(int k, int changed) {
        Node &v = nodes[k];
        int fixed = 1 - changed;
        while (true) {
            v.bridge[changed] = tangent(v.child[changed], v.bridge[fixed], changed);
            int next = neighbor(v.child[fixed], v.bridge[fixed], changed);
            if (next == -1 || above(v.bridge[0], next, v.bridge[1])) return;
            v.bridge[fixed] = next;
        }
    }

    int build(int l, int r) {
        if (r - l == 1) {
            nodes.push_back({{-1, -1}, {l, l}, l});
        } else {
            int m = l + (r - l) / 2;
            int left = build(l, m), right = build(m, r);
            nodes.push_back({{left, right}, {l, r - 1}, m});
            repair(int(nodes.size()) - 1, 0);
        }
        return int(nodes.size()) - 1;
    }

    int erase(int k, int p) {
        Node &v = nodes[k];
        if (v.child[0] == -1) return -1;
        int side = p >= v.split;
        v.child[side] = erase(v.child[side], p);
        if (v.child[side] == -1) return v.child[1 - side];
        if (p == v.bridge[side]) repair(k, side);
        return k;
    }

public:
    Chain(const vector<IntPoint> &points, bool upper) : points(points), upper(upper) {
        nodes.reserve(2 * points.size());
        root = build(0, points.size());
    }

    int first() const {
        int k = root;
        while (nodes[k].child[0] != -1) k = nodes[k].child[0];
        return nodes[k].bridge[0];
    }

    int next(int p) const { return neighbor(root, p, 1); }
    void erase(int p) { root = erase(root, p); }
    bool empty() const { return root == -1; }
};

}

vector<int> convex_layers(const vector<IntPoint> &points) {
    int n = points.size();
    if (n == 0) return {};
    vector<int> order(n), result(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    sort(order.begin(), order.end(), [&](int a, int b) { return points[a] < points[b]; });
    vector<IntPoint> sorted;
    for (int i : order) {
        if (sorted.empty() || sorted.back() != points[i]) sorted.push_back(points[i]);
        result[i] = int(sorted.size()) - 1;
    }

    convex_layers_detail::Chain upper(sorted, true), lower(sorted, false);
    vector<int> layer(sorted.size()), boundary;
    for (int depth = 1; !upper.empty(); ++depth) {
        boundary.clear();
        for (auto *chain : {&upper, &lower}) {
            for (int p = chain->first(); p != -1; p = chain->next(p)) {
                if (layer[p] != 0) continue;
                layer[p] = depth;
                boundary.push_back(p);
            }
        }
        for (int p : boundary) {
            upper.erase(p);
            lower.erase(p);
        }
    }
    for (int &p : result) p = layer[p];
    return result;
}

#endif

/**
 * @brief 整数点集合の凸包層分解
 */
