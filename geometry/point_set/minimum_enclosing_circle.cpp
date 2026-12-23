#ifndef FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_MINIMUM_ENCLOSING_CIRCLE_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POINT_SET_MINIMUM_ENCLOSING_CIRCLE_CPP

#include "../basic/int_point.cpp"

struct MinimumEnclosingCircleResult {
    struct Center {
        long double x, y;
    };
    Center center;
    long double radius;
    vector<int> boundary_indices;
};

namespace minimum_enclosing_circle_detail {
using Wide = __int128_t;

struct Disk {
    int size = 0;
    IntPoint a, b, c;
    long long quadratic = 1;
    Wide linear_x = 0, linear_y = 0;

    Disk() = default;

    Disk(int size, IntPoint a, IntPoint b, IntPoint c) : size(size), a(a), b(b), c(c) {
        if (size != 3) return;
        Wide ux = Wide(b.x) - a.x, uy = Wide(b.y) - a.y;
        Wide vx = Wide(c.x) - a.x, vy = Wide(c.y) - a.y;
        Wide u2 = ux * ux + uy * uy, v2 = vx * vx + vy * vy;
        quadratic = static_cast<long long>(ux * vy - uy * vx);
        linear_x = v2 * uy - u2 * vy;
        linear_y = u2 * vx - v2 * ux;
    }

    Wide power(const IntPoint &p) const {
        if (!size) return 1;
        long long x = p.x - a.x, y = p.y - a.y;
        if (size == 2) return x * (p.x - b.x) + y * (p.y - b.y);
        long long squared = x * x + y * y;
        if (size == 1) return squared;
        return Wide(quadratic) * squared + linear_x * x + linear_y * y;
    }

    int side(const IntPoint &p) const {
        Wide value = power(p);
        return (value > 0) - (value < 0);
    }
};

inline Disk through_three(IntPoint a, IntPoint b, IntPoint c) {
    Wide orientation = cross_i128(a, b, c);
    if (orientation == 0) {
        if (b < a) swap(a, b);
        if (c < a) swap(a, c);
        if (b < c) swap(b, c);
        return {2, a, b, {}};
    }
    if (orientation < 0) swap(b, c);
    return {3, a, b, c};
}

inline Disk enclose(const vector<IntPoint> &points, const int *order, int n) {
    Disk disk;
    for (int i = 0; i < n; ++i) {
        const auto &a = points[order[i]];
        if (disk.power(a) <= 0) continue;
        disk.size = 1;
        disk.a = a;
        for (int j = 0; j < i; ++j) {
            const auto &b = points[order[j]];
            if (disk.power(b) <= 0) continue;
            disk.size = 2;
            disk.a = a;
            disk.b = b;
            for (int k = 0; k < j; ++k) {
                const auto &c = points[order[k]];
                if (disk.power(c) > 0) disk = through_three(a, b, c);
            }
        }
    }
    return disk;
}

inline Disk solve(const vector<IntPoint> &points, uint64_t seed) {
    int n = points.size();
    constexpr int initial = 16;
    constexpr int extra = 9;
    int sample[initial + extra];
    int size = min(initial, n / 64 + 1);
    const int limit = size + extra;
    minstd_rand draw(seed);
    sample[0] = 0;
    for (int i = 1; i < size; ++i) sample[i] = draw() % n;
    while (true) {
        Disk disk = enclose(points, sample, size);
        Wide farthest = 0;
        int index = -1;
        for (int i = 0; i < n; ++i) {
            Wide value = disk.power(points[i]);
            if (value > farthest) {
                farthest = value;
                index = i;
            }
        }
        if (index < 0) return disk;
        if (size == limit) break;
        sample[size++] = index;
    }
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    mt19937_64 rng(seed);
    shuffle(order.begin(), order.end(), rng);
    return enclose(points, order.data(), n);
}
}

inline optional<MinimumEnclosingCircleResult> minimum_enclosing_circle(
    const vector<IntPoint> &points, uint64_t seed = random_device{}()) {
    using namespace minimum_enclosing_circle_detail;
    assert(points.size() <= size_t(numeric_limits<int>::max()));
    int n = points.size();
    if (n == 0) return nullopt;
    Disk disk = solve(points, seed);
    long double x = 0, y = 0;
    if (disk.size == 2) {
        x = (Wide(disk.b.x) - disk.a.x) / 2.0L;
        y = (Wide(disk.b.y) - disk.a.y) / 2.0L;
    } else if (disk.size == 3) {
        long double denominator = 2.0L * disk.quadratic;
        x = -disk.linear_x / denominator;
        y = -disk.linear_y / denominator;
    }
    MinimumEnclosingCircleResult result{{disk.a.x + x, disk.a.y + y}, hypotl(x, y), {}};
    for (int i = 0; i < n; ++i) {
        if (disk.power(points[i]) == 0) result.boundary_indices.push_back(i);
    }
    return result;
}

#endif

/**
 * @brief 最小包含円
 */
