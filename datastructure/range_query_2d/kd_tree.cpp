#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_KD_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_KD_TREE_CPP

template<class T>
class KDTree {
public:
    using Coord = long long;
    using Distance = __int128_t;

    struct Point {
        Coord x, y;
        T w;
    };

    explicit KDTree(const std::vector<Point>& points) : nodes(points.size()) {
        for (int i = 0; i < (int)points.size(); ++i) nodes[i].id = i;
        build(points, 0, nodes.size(), false);
    }

    int nearest(Coord x, Coord y) const {
        int best = -1;
        SquaredDistance distance{};
        nearest(0, nodes.size(), x, y, best, distance);
        return best;
    }

    template<class F>
    void enumerate_within(Coord x, Coord y, Distance radius_squared, F&& f) const {
        if (radius_squared < 0) return;
        enumerate_within(0, nodes.size(), x, y, radius_squared, f);
    }

    template<class F>
    void enumerate_rectangle(Coord l, Coord d, Coord r, Coord u, F&& f) const {
        if (l >= r || d >= u) return;
        enumerate_rectangle(0, nodes.size(), {l, d, r, u}, f);
    }

    T sum(Coord l, Coord d, Coord r, Coord u) const {
        if (l >= r || d >= u) return T{};
        return sum(0, nodes.size(), {l, d, r, u});
    }

private:
    using SquaredDistance = std::pair<bool, __uint128_t>;

    struct Node {
        int id;
        Point point;
        Coord xmin, ymin, xmax, ymax;
        T total;
    };

    std::vector<Node> nodes;

    void build(const std::vector<Point>& points, int l, int r, bool by_y) {
        if (l == r) return;
        int m = l + (r - l) / 2;
        std::nth_element(nodes.begin() + l, nodes.begin() + m, nodes.begin() + r,
                         [&](const Node& a, const Node& b) {
            const auto& p = points[a.id];
            const auto& q = points[b.id];
            if (by_y) return std::tie(p.y, p.x, a.id) < std::tie(q.y, q.x, b.id);
            return std::tie(p.x, p.y, a.id) < std::tie(q.x, q.y, b.id);
        });
        auto& node = nodes[m];
        node.point = points[node.id];
        const auto& p = node.point;
        node.xmin = node.xmax = p.x;
        node.ymin = node.ymax = p.y;
        node.total = p.w;
        auto add_child = [&](int first, int last) {
            if (first == last) return;
            build(points, first, last, !by_y);
            const auto& child = nodes[first + (last - first) / 2];
            node.xmin = std::min(node.xmin, child.xmin);
            node.xmax = std::max(node.xmax, child.xmax);
            node.ymin = std::min(node.ymin, child.ymin);
            node.ymax = std::max(node.ymax, child.ymax);
            node.total += child.total;
        };
        add_child(l, m);
        add_child(m + 1, r);
    }

    static SquaredDistance squared_distance(Coord x, Coord y, Coord px, Coord py) {
        auto square = [](Coord a, Coord b) {
            using U = unsigned long long;
            U d = a < b ? U(b) - a : U(a) - b;
            return __uint128_t(d) * d;
        };
        auto xx = square(x, px), sum = xx + square(y, py);
        return {sum < xx, sum};
    }

    static SquaredDistance lower_bound(const Node& node, Coord x, Coord y) {
        return squared_distance(x, y, std::clamp(x, node.xmin, node.xmax),
                                std::clamp(y, node.ymin, node.ymax));
    }

    void nearest(int l, int r, Coord x, Coord y, int& best, SquaredDistance& distance) const {
        if (l == r) return;
        int m = l + (r - l) / 2;
        const auto& node = nodes[m];
        auto candidate = squared_distance(x, y, node.point.x, node.point.y);
        if (best < 0 || candidate < distance) {
            best = node.id;
            distance = candidate;
        }
        if (l == m) return;
        auto left = lower_bound(nodes[l + (m - l) / 2], x, y);
        if (m + 1 == r) {
            if (left < distance) nearest(l, m, x, y, best, distance);
            return;
        }
        auto right = lower_bound(nodes[m + 1 + (r - m - 1) / 2], x, y);
        if (right < left) {
            if (right < distance) nearest(m + 1, r, x, y, best, distance);
            if (left < distance) nearest(l, m, x, y, best, distance);
        } else {
            if (left < distance) nearest(l, m, x, y, best, distance);
            if (right < distance) nearest(m + 1, r, x, y, best, distance);
        }
    }

    template<class F>
    void enumerate_within(int l, int r, Coord x, Coord y, __uint128_t radius_squared, F& f) const {
        if (l == r) return;
        int m = l + (r - l) / 2;
        const auto& node = nodes[m];
        auto within = [&](SquaredDistance d) { return !d.first && d.second <= radius_squared; };
        if (!within(lower_bound(node, x, y))) return;
        if (within(squared_distance(x, y, node.point.x, node.point.y))) f(node.id);
        enumerate_within(l, m, x, y, radius_squared, f);
        enumerate_within(m + 1, r, x, y, radius_squared, f);
    }

    struct Rectangle {
        Coord l, d, r, u;

        bool disjoint(const Node& node) const {
            return node.xmax < l || r <= node.xmin || node.ymax < d || u <= node.ymin;
        }

        bool covers(const Node& node) const {
            return l <= node.xmin && node.xmax < r && d <= node.ymin && node.ymax < u;
        }

        bool contains(const Point& p) const {
            return l <= p.x && p.x < r && d <= p.y && p.y < u;
        }
    };

    template<class F>
    void enumerate_rectangle(int first, int last, const Rectangle& rect, F& f) const {
        if (first == last) return;
        int m = first + (last - first) / 2;
        const auto& node = nodes[m];
        if (rect.disjoint(node)) return;
        if (rect.covers(node)) {
            for (int i = first; i < last; ++i) f(nodes[i].id);
            return;
        }
        if (rect.contains(node.point)) f(node.id);
        enumerate_rectangle(first, m, rect, f);
        enumerate_rectangle(m + 1, last, rect, f);
    }

    T sum(int first, int last, const Rectangle& rect) const {
        if (first == last) return T{};
        int m = first + (last - first) / 2;
        const auto& node = nodes[m];
        if (rect.disjoint(node)) return T{};
        if (rect.covers(node)) return node.total;
        T result = rect.contains(node.point) ? node.point.w : T{};
        result += sum(first, m, rect);
        result += sum(m + 1, last, rect);
        return result;
    }
};

#endif

/**
 * @brief 2次元 kd 木
 */
