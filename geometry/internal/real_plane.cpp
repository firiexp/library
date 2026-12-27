#ifndef FIRIEXP_LIBRARY_GEOMETRY_INTERNAL_REAL_PLANE_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_INTERNAL_REAL_PLANE_CPP

using geometry_real = double;
inline constexpr geometry_real EPS = 1e-10;
inline const geometry_real pi = acos(-1);

struct Point {
    geometry_real x = 0, y = 0;
    Point& operator+=(const Point a) { x += a.x; y += a.y; return *this; }
    Point& operator-=(const Point a) { x -= a.x; y -= a.y; return *this; }
    Point& operator*=(const geometry_real k) { x *= k; y *= k; return *this; }
    Point& operator/=(const geometry_real k) { x /= k; y /= k; return *this; }
    Point operator+(const Point a) const { return Point(*this) += a; }
    Point operator-(const Point a) const { return Point(*this) -= a; }
    Point operator*(const geometry_real k) const { return Point(*this) *= k; }
    Point operator/(const geometry_real k) const { return Point(*this) /= k; }
    bool operator<(const Point &a) const { return (x != a.x ? x < a.x : y < a.y); }
    Point() = default;
    explicit Point(geometry_real x) : Point(x, 0) {}
    Point(geometry_real x, geometry_real y) : x(x), y(y) {}
};

inline bool sorty(Point a, Point b) {
    return (a.y != b.y ? a.y < b.y : a.x < b.x);
}

inline istream &operator>>(istream &s, Point &P) {
    s >> P.x >> P.y;
    return s;
}

inline geometry_real dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }

inline geometry_real cross(Point a, Point b) { return a.x * b.y - a.y * b.x; }

inline geometry_real abs(Point a) { return sqrt(dot(a, a)); }

inline geometry_real angle(Point A, Point B) {
    return atan2(fabs(cross(A, B)), dot(A, B));
}

struct Line {
    Point a, b;

    Line() : Line({0, 0}, {1, 0}) {}
    Line(Point x, Point y) : a(x), b(y) {}
};

using Polygon = vector<Point>;

inline geometry_real area(const Polygon &v) {
    if (v.size() < 3)
        return 0.0;
    geometry_real ans = 0.0;
    for (size_t i = 2; i < v.size(); ++i) {
        ans += cross(v[i - 1] - v[0], v[i] - v[0]);
    }
    return ans / 2;
}

#endif

/**
 * @brief 実数座標の点と直線
 */
