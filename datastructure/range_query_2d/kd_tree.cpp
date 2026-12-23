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

    explicit KDTree(const std::vector<Point>& input) : ids(input.size()) {
        assert(input.size() <= std::numeric_limits<int>::max());
        int n = input.size();
        if (n == 0) return;
        for (int i = 0; i < n; ++i) ids[i] = i;
        build(input, 0, n, false);
        xs.reserve(n);
        ys.reserve(n);
        weights.reserve(n);
        for (int id : ids) {
            xs.push_back(input[id].x);
            ys.push_back(input[id].y);
            weights.push_back(input[id].w);
        }
    }

    int nearest(Coord x, Coord y) const {
        int best = -1;
        SquaredDistance distance{};
        if (!nodes.empty()) nearest(0, x, y, best, distance);
        return best;
    }

    template<class F>
    void enumerate_within(Coord x, Coord y, Distance radius_squared, F&& f) const {
        if (radius_squared < 0) return;
        enumerate(Circle{x, y, __uint128_t(radius_squared)}, f);
    }

    template<class F>
    void enumerate_rectangle(Coord l, Coord d, Coord r, Coord u, F&& f) const {
        if (l >= r || d >= u) return;
        enumerate(Rectangle{l, d, r, u}, f);
    }

    T sum(Coord l, Coord d, Coord r, Coord u) const {
        if (l >= r || d >= u) return T{};
        T result{};
        Rectangle rect{l, d, r, u};
        visit(rect, [&](const Node& node) { result += node.total; }, [&](const Node& node) {
            if constexpr (std::is_integral_v<T>) {
                bool all_x = l <= node.xmin && node.xmax < r;
                bool all_y = d <= node.ymin && node.ymax < u;
                if (all_x || all_y) {
                    const auto& axis = all_x ? ys : xs;
                    U start = U(all_x ? d : l), width = U(all_x ? u : r) - start;
                    for (int i = node.first; i < node.last; ++i)
                        result += weights[i] * T(U(axis[i]) - start < width);
                    return;
                }
            }
            for (int i = node.first; i < node.last; ++i) {
                if (rect.contains(xs[i], ys[i])) result += weights[i];
            }
        });
        return result;
    }

private:
    using U = unsigned long long;
    static_assert(std::numeric_limits<U>::digits == 64);
    static constexpr int bucket = 32;
    using SquaredDistance = std::pair<bool, __uint128_t>;

    struct Node {
        Coord xmin, ymin, xmax, ymax;
        T total;
        int first, last, past, right = -1;

        bool leaf() const { return right == -1; }
    };

    std::vector<int> ids;
    std::vector<Coord> xs, ys;
    std::vector<T> weights;
    std::vector<Node> nodes;

    int build(const std::vector<Point>& input, int l, int r, bool by_y) {
        int blocks = (r - l - 1) / bucket + 1;
        const auto& first = input[ids[l]];
        bool same = blocks > 1 && std::all_of(ids.begin() + l + 1, ids.begin() + r, [&](int id) {
            return input[id].x == first.x && input[id].y == first.y;
        });
        if (nodes.empty() && !same) nodes.reserve(2 * blocks - 1);
        int i = nodes.size();
        nodes.emplace_back();
        if (blocks == 1 || same) {
            auto& node = nodes[i];
            node.xmin = node.xmax = first.x;
            node.ymin = node.ymax = first.y;
            node.total = T{};
            for (int j = l; j < r; ++j) {
                const auto& q = input[ids[j]];
                node.xmin = std::min(node.xmin, q.x);
                node.xmax = std::max(node.xmax, q.x);
                node.ymin = std::min(node.ymin, q.y);
                node.ymax = std::max(node.ymax, q.y);
                node.total += q.w;
            }
        } else {
            int m = l + (blocks / 2) * bucket;
            std::nth_element(ids.begin() + l, ids.begin() + m, ids.begin() + r, [&](int a, int b) {
                const auto& p = input[a];
                const auto& q = input[b];
                if (by_y) return std::tie(p.y, p.x) < std::tie(q.y, q.x);
                return std::tie(p.x, p.y) < std::tie(q.x, q.y);
            });
            int left = build(input, l, m, !by_y);
            int right = build(input, m, r, !by_y);
            const auto& a = nodes[left];
            const auto& b = nodes[right];
            auto& node = nodes[i];
            node.xmin = std::min(a.xmin, b.xmin);
            node.xmax = std::max(a.xmax, b.xmax);
            node.ymin = std::min(a.ymin, b.ymin);
            node.ymax = std::max(a.ymax, b.ymax);
            node.right = right;
            node.total = a.total;
            node.total += b.total;
        }
        nodes[i].first = l;
        nodes[i].last = r;
        nodes[i].past = nodes.size();
        return i;
    }

    static U gap(Coord a, Coord b) {
        return a < b ? U(b) - U(a) : U(a) - U(b);
    }

    static __uint128_t square(U d) { return __uint128_t(d) * d; }

    static SquaredDistance squared_distance(Coord x, Coord y, Coord px, Coord py) {
        auto xx = square(gap(x, px)), sum = xx + square(gap(y, py));
        return {sum < xx, sum};
    }

    static SquaredDistance lower_bound(const Node& node, Coord x, Coord y) {
        return squared_distance(x, y, std::clamp(x, node.xmin, node.xmax),
                                std::clamp(y, node.ymin, node.ymax));
    }

    void nearest(int i, Coord x, Coord y, int& best, SquaredDistance& distance) const {
        const auto& node = nodes[i];
        if (node.leaf()) {
            bool same = node.xmin == node.xmax && node.ymin == node.ymax;
            int last = same ? node.first + 1 : node.last;
            for (int j = node.first; j < last; ++j) {
                auto candidate = squared_distance(x, y, xs[j], ys[j]);
                if (best < 0 || candidate < distance) {
                    best = ids[j];
                    distance = candidate;
                }
            }
            return;
        }
        int a = i + 1, b = node.right;
        auto left = lower_bound(nodes[a], x, y);
        auto right = lower_bound(nodes[b], x, y);
        if (right < left) {
            std::swap(a, b);
            std::swap(left, right);
        }
        if (best < 0 || left < distance) nearest(a, x, y, best, distance);
        if (best < 0 || right < distance) nearest(b, x, y, best, distance);
    }

    struct Circle {
        Coord x, y;
        __uint128_t radius;

        bool disjoint(const Node& node) const {
            return !contains(std::clamp(x, node.xmin, node.xmax), std::clamp(y, node.ymin, node.ymax));
        }

        bool covers(const Node& node) const {
            auto dx = square(std::max(gap(x, node.xmin), gap(x, node.xmax)));
            return dx <= radius && square(std::max(gap(y, node.ymin), gap(y, node.ymax))) <= radius - dx;
        }

        bool contains(Coord px, Coord py) const {
            auto d = squared_distance(x, y, px, py);
            return !d.first && d.second <= radius;
        }
    };

    struct Rectangle {
        Coord l, d, r, u;

        bool disjoint(const Node& node) const {
            return node.xmax < l || r <= node.xmin || node.ymax < d || u <= node.ymin;
        }

        bool covers(const Node& node) const {
            return l <= node.xmin && node.xmax < r && d <= node.ymin && node.ymax < u;
        }

        bool contains(Coord px, Coord py) const {
            return U(px) - U(l) < U(r) - U(l) && U(py) - U(d) < U(u) - U(d);
        }
    };

    template<class Region, class All, class Partial>
    void visit(const Region& area, All all, Partial partial) const {
        for (int i = 0; i < int(nodes.size());) {
            const auto& node = nodes[i];
            if (area.disjoint(node)) {
                i = node.past;
            } else if (area.covers(node)) {
                all(node);
                i = node.past;
            } else {
                if (node.leaf()) partial(node);
                ++i;
            }
        }
    }

    template<class Region, class F>
    void enumerate(const Region& area, F& f) const {
        visit(area, [&](const Node& node) {
            for (int i = node.first; i < node.last; ++i) f(ids[i]);
        }, [&](const Node& node) {
            for (int i = node.first; i < node.last; ++i) if (area.contains(xs[i], ys[i])) f(ids[i]);
        });
    }
};

#endif

/**
 * @brief 2次元 kd 木
 */
