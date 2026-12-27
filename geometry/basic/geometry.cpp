#ifndef FIRIEXP_LIBRARY_GEOMETRY_BASIC_GEOMETRY_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_BASIC_GEOMETRY_CPP

using geometry_real = double;
static constexpr geometry_real EPS = 1e-10;
const geometry_real pi = acos(-1);

struct Point {
    geometry_real x = 0, y = 0;
    Point& operator+=(const Point a) { x += a.x; y += a.y;  return *this; }
    Point& operator-=(const Point a) { x -= a.x; y -= a.y;  return *this; }
    Point& operator*=(const geometry_real k) { x *= k; y *= k;  return *this; }
    Point& operator/=(const geometry_real k) { x /= k; y /= k;  return *this; }
    Point operator+(const Point a) const {return Point(*this) += a; }
    Point operator-(const Point a) const {return Point(*this) -= a; }
    Point operator*(const geometry_real k) const {return Point(*this) *= k; }
    Point operator/(const geometry_real k) const {return Point(*this) /= k; }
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

static constexpr int COUNTER_CLOCKWISE = 1;
static constexpr int CLOCKWISE = -1;
static constexpr int ONLINE_BACK = 2;
static constexpr int ONLINE_FRONT = -2;
static constexpr int ON_SEGMENT = 0;

inline int ccw(Point a, Point b, Point c) {
    b -= a;
    c -= a;
    double length = abs(b), side = cross(b, c);
    if (side > EPS * length)
        return COUNTER_CLOCKWISE;
    if (side < -EPS * length)
        return CLOCKWISE;
    if (dot(b, c) < 0)
        return ONLINE_BACK;
    if (length < abs(c))
        return ONLINE_FRONT;
    return ON_SEGMENT;
}

struct Segment {
    Point a, b;

    Segment() = default;
    Segment(Point x, Point y) : a(x), b(y) {};
};

struct Line {
    Point a, b;

    Line() : Line({0, 0}, {1, 0}) {}
    Line(Point x, Point y) : a(x), b(y) {};
};

struct Circle {
    Point c;
    geometry_real r = 0;

    Circle() = default;
    Circle(Point c, geometry_real r) : c(c), r(r) {};
};

using Polygon = vector<Point>;

inline bool intersect(Segment s, Line t) {
    int a = ccw(t.a, t.b, s.a), b = ccw(t.a, t.b, s.b);
    return (!(a & 1) || !(b & 1) || a != b);
}

inline Point polar(double r, double t) {
    return Point(r * cos(t), r * sin(t));
}

inline double arg(Point p) {
    return atan2(p.y, p.x);
}

static constexpr int CONTAIN = 0;
static constexpr int INSCRIBE = 1;
static constexpr int INTERSECT = 2;
static constexpr int CIRCUMSCRIBED = 3;
static constexpr int SEPARATE = 4;

namespace geometry_circle_detail {
    inline double tolerance(double scale) {
        return min(EPS, scale * sqrt(numeric_limits<double>::epsilon()));
    }

    inline int position(double small, double large, double d) {
        double tol = tolerance(min(small, d));
        double outer = (d - large) - small;
        if (outer > tol) return SEPARATE;
        if (outer >= -tol) return CIRCUMSCRIBED;
        double inner = (max(d, small) - large) + min(d, small);
        if (inner < -tol) return CONTAIN;
        if (inner <= tol) return INSCRIBE;
        return INTERSECT;
    }

    inline pair<double, double> chord(double r, double other, double d) {
        double a = max(r, d), b = min(r, d);
        double x = clamp((b * b + (a - other) * (a + other)) / (2 * d), -r, r);
        return {x, sqrt((r - x) * (r + x))};
    }

    inline double segment_area(double r, double x, double h) {
        double angle = 2 * atan2(h, x);
        if (angle < 1e-3) {
            double arc = r * angle;
            return arc * arc * angle * (1 - angle * angle / 20) / 12;
        }
        return r * r * (angle - sin(angle)) / 2;
    }
}

inline int intersect(Circle c1, Circle c2) {
    return geometry_circle_detail::position(min(c1.r, c2.r), max(c1.r, c2.r), abs(c1.c - c2.c));
}

inline geometry_real distance(Line l, Point c) {
    return abs(cross(l.b - l.a, c - l.a) / abs(l.b - l.a));
}

inline geometry_real distance(Segment s, Point c) {
    Point direction = s.b - s.a;
    if (dot(direction, c - s.a) <= 0) return abs(c - s.a);
    if (dot(direction, c - s.b) >= 0) return abs(c - s.b);
    return fabs(cross(direction, c - s.a)) / abs(direction);
}

inline bool intersect(Segment s, Segment t) {
    if (s.a.x == s.b.x && s.a.y == s.b.y) return distance(t, s.a) <= EPS;
    if (t.a.x == t.b.x && t.a.y == t.b.y) return distance(s, t.a) <= EPS;
    return (ccw(s.a, s.b, t.a) * ccw(s.a, s.b, t.b) <= 0 &&
            ccw(t.a, t.b, s.a) * ccw(t.a, t.b, s.b) <= 0);
}

inline geometry_real distance(Segment s, Segment t) {
    if (intersect(s, t))
        return 0.0;
    return min({distance(s, t.a), distance(s, t.b),
                distance(t, s.a), distance(t, s.b)});
}

inline Point project(Line l, Point p) {
    Point Q = l.b - l.a;
    return l.a + Q * (dot(p - l.a, Q) / dot(Q, Q));
}

inline Point project(Segment s, Point p) {
    return project(Line(s.a, s.b), p);
}

inline Point reflect(Line l, Point p) {
    return project(l, p) * 2 - p;
}

inline Point reflect(Segment s, Point p) {
    return reflect(Line(s.a, s.b), p);
}

namespace geometry_direction_detail {
    inline bool near_zero(double product, Point u, Point v) {
        return product == 0 || fabs(product) < EPS * abs(u) * abs(v);
    }
}

inline bool is_orthogonal(Segment s, Segment t) {
    Point u = s.b - s.a, v = t.b - t.a;
    return geometry_direction_detail::near_zero(dot(u, v), u, v);
}

inline bool is_parallel(Segment s, Segment t) {
    Point u = s.b - s.a, v = t.b - t.a;
    return geometry_direction_detail::near_zero(cross(u, v), u, v);
}

inline Point crossPoint(Segment s, Segment t) {
    Point u = s.b - s.a, v = t.b - t.a;
    double d1 = cross(u, v), d2 = cross(u, s.a - t.a);
    if (d1 == 0 || (geometry_direction_detail::near_zero(d1, u, v) && fabs(d2) < EPS * abs(u))) {
        Point p = clamp(t.a, min(s.a, s.b), max(s.a, s.b));
        if (d1 == 0 || (distance(s, p) < EPS && distance(t, p) < EPS))
            return p;
    }
    return t.a + v * (d2 / d1);
}

inline Point crossPoint(Line s, Line t) {
    Point u = s.b - s.a, v = t.b - t.a;
    double d1 = cross(u, v), d2 = cross(u, s.a - t.a);
    if (geometry_direction_detail::near_zero(d1, u, v) && fabs(d2) < EPS * abs(u))
        return t.a;
    return t.a + v * (d2 / d1);
}

inline Polygon crossPoint(Circle c, Line l) {
    Point direction = l.b - l.a;
    double length = abs(direction);
    double offset = cross(direction, c.c - l.a) / length;
    double d = fabs(offset);
    double tol = geometry_circle_detail::tolerance(c.r);
    if (d > c.r + tol) return {};
    Point q = direction / length;
    Point p = c.c - Point(-q.y, q.x) * offset;
    if (d >= c.r - tol) return {p};
    double k = sqrt((c.r - d) * (c.r + d));
    return {p - q * k, p + q * k};
}

inline Polygon crossPoint(Circle c, Segment s) {
    Point direction = s.b - s.a;
    double tol = EPS * abs(direction);
    if (tol == 0) return {};
    auto tmp = crossPoint(c, Line(s.a, s.b));
    Polygon ret;
    for (auto &&i: tmp) {
        if (dot(direction, i - s.a) > -tol && dot(direction, i - s.b) < tol)
            ret.emplace_back(i);
    }
    return ret;
}

inline Polygon crossPoint(Circle c1, Circle c2) {
    Point delta = c2.c - c1.c;
    double d = abs(delta);
    bool reversed = c1.r > c2.r;
    if (reversed) swap(c1, c2);
    if (d == 0) {
        if (c2.r == 0) return {c1.c};
        return {};
    }
    int relation = geometry_circle_detail::position(c1.r, c2.r, d);
    if (relation == SEPARATE || relation == CONTAIN) return {};
    Point u = delta / d;
    Point axis = reversed ? u * -1 : u;
    if (relation == CIRCUMSCRIBED) return {c1.c + axis * c1.r};
    if (relation == INSCRIBE) return {c1.c - axis * c1.r};
    auto [x, h] = geometry_circle_detail::chord(c1.r, c2.r, d);
    Point mid = c1.c + axis * x, offset = Point(-u.y, u.x) * h;
    return {mid + offset, mid - offset};
}

inline Polygon tangent(Circle c, Point p) {
    Point delta = p - c.c;
    double d = abs(delta);
    if (c.r == 0) return {c.c};
    double tol = geometry_circle_detail::tolerance(c.r);
    if (d < c.r - tol) return {};
    if (d <= c.r + tol) return {p};
    Point u = delta / d;
    Point mid = c.c + u * (c.r * (c.r / d));
    double h = c.r * sqrt(((d - c.r) / d) * (1 + c.r / d));
    Point offset = Point(-u.y, u.x) * h;
    return {mid + offset, mid - offset};
}

inline vector<Line> tangent(Circle c1, Circle c2) {
    vector<Line> ret;
    if (c1.r < c2.r)
        swap(c1, c2);
    Point delta = c2.c - c1.c;
    double d = abs(delta);
    if (d == 0) return {};
    Point u = delta / d;
    Point v(-u.y, u.x);
    double tol = geometry_circle_detail::tolerance(min(c2.r, d));
    for (int i : {-1, 1}) {
        double gap = i < 0 ? (max(d, c2.r) - c1.r) + min(d, c2.r) : (d - c1.r) - c2.r;
        if (gap < -tol) continue;
        if (gap <= tol) {
            Point contact = c1.c + u * c1.r;
            ret.emplace_back(contact, contact + v * c1.r);
        } else {
            double h = (c1.r + i * c2.r) / d;
            Point u2 = u * h, v2 = v * sqrt((gap / d) * (1 + h));
            ret.emplace_back(c1.c + (u2 + v2) * c1.r, c2.c - (u2 + v2) * c2.r * i);
            ret.emplace_back(c1.c + (u2 - v2) * c1.r, c2.c - (u2 - v2) * c2.r * i);
        }
    }
    return ret;
}

inline geometry_real area(const Polygon &v) {
    if (v.size() < 3)
        return 0.0;
    geometry_real ans = 0.0;
    for (size_t i = 2; i < v.size(); ++i) {
        ans += cross(v[i - 1] - v[0], v[i] - v[0]);
    }
    return ans / 2;
}

inline geometry_real area(Circle c, const Polygon &v) {
    int n = v.size();
    if (c.r == 0 || n < 3) return 0;
    double twice_area = 0, radius2 = c.r * c.r;
    for (int i = 0; i < n; ++i) {
        Point a = v[i] - c.c, b = v[(i + 1) % n] - c.c;
        Point edge = b - a;
        double length = abs(edge);
        if (length == 0) continue;
        if (dot(a, a) <= radius2 && dot(b, b) <= radius2) {
            twice_area += cross(a, b);
            continue;
        }
        Point direction = edge / length;
        double height = cross(a, direction);
        double start = dot(a, direction), end = dot(b, direction);
        double half_chord = sqrt(max(0.0, (c.r - fabs(height)) * (c.r + fabs(height))));
        double left = max(start, -half_chord), right = min(end, half_chord);
        if (left >= right) {
            twice_area += radius2 * atan2(cross(a, b), dot(a, b));
            continue;
        }
        auto sector = [&](double x, double y) {
            return radius2 * atan2(height * (y - x), height * height + x * y);
        };
        if (start < left) twice_area += sector(start, left);
        twice_area += height * (right - left);
        if (right < end) twice_area += sector(right, end);
    }
    return twice_area / 2;
}

inline geometry_real area(Circle a, Circle b) {
    if (a.r > b.r) swap(a, b);
    double d = abs(a.c - b.c);
    int relation = geometry_circle_detail::position(a.r, b.r, d);
    if (relation == CONTAIN || relation == INSCRIBE) return pi * a.r * a.r;
    if (relation == SEPARATE || relation == CIRCUMSCRIBED) return 0;
    auto [x, h] = geometry_circle_detail::chord(a.r, b.r, d);
    return geometry_circle_detail::segment_area(a.r, x, h)
         + geometry_circle_detail::segment_area(b.r, d - x, h);
}

inline Polygon convex_hull(Polygon v) {
    int n = v.size();
    if (n <= 1) return v;
    sort(v.begin(), v.end(), sorty);
    int first_turn = 2;
    while (first_turn < n && cross(v[first_turn - 1] - v[first_turn - 2],
                                   v[first_turn] - v[first_turn - 1]) == 0)
        ++first_turn;
    if (first_turn == n) return v;
    int k = 0;
    Polygon ret(n * 2);
    for (int i = 0; i < n; ++i) {
        while (k > 1 && cross(ret[k - 1] - ret[k - 2], v[i] - ret[k - 1]) < 0)
            k--;
        ret[k++] = v[i];
    }
    for (int i = n - 2, t = k; i >= 0; i--) {
        while (k > t && cross(ret[k - 1] - ret[k - 2], v[i] - ret[k - 1]) < 0)
            k--;
        ret[k++] = v[i];
    }
    ret.resize(k - 1);
    return ret;
}

inline bool is_convex(const Polygon &v) {
    int n = v.size();
    for (int i = 0; i < n; ++i) {
        if (ccw(v[(i + n - 1) % n], v[i], v[(i + 1) % n]) == CLOCKWISE)
            return false;
    }
    return true;
}

inline int contains(const Polygon &v, Point p) {
    int n = v.size();
    bool x = false;
    static constexpr int IN = 2, ON = 1, OUT = 0;
    for (int i = 0; i < n; ++i) {
        Point a = v[i] - p, b = v[(i + 1) % n] - p;
        if (a.y > b.y)
            swap(a, b);
        if (a.y > EPS || b.y < -EPS) continue;
        if (distance(Segment(v[i], v[(i + 1) % n]), p) <= EPS)
            return ON;
        if (a.y <= 0 && 0 < b.y && cross(a, b) > 0)
            x = !x;
    }
    return (x ? IN : OUT);
}

inline int contains_convex(const Polygon &v, Point p) {
    int a = 1, b = int(v.size()) - 1;
    static constexpr int IN = 2, ON = 1, OUT = 0;
    if (v.empty())
        return OUT;
    if (v.size() < 3)
        return ccw(v.front(), v.back(), p) == ON_SEGMENT ? ON : OUT;
    auto end_of_ray = [&](bool reverse) {
        int l = 1, r = v.size();
        auto index = [&](int i) { return reverse ? int(v.size()) - i : i; };
        while (r - l > 1) {
            int m = (l + r) / 2;
            if (ccw(v[0], v[index(1)], v[index(m)]) == ONLINE_FRONT) l = m;
            else r = m;
        }
        return index(l);
    };
    int orientation = ccw(v[0], v[a], v[b]);
    int la = ccw(v[0], v[a], p), lb = ccw(v[0], v[b], p);
    if ((orientation & 1) == 0 || la == ONLINE_FRONT) {
        a = end_of_ray(false);
        la = ccw(v[0], v[a], p);
    }
    if ((orientation & 1) == 0 || lb == ONLINE_FRONT) {
        b = end_of_ray(true);
        lb = ccw(v[0], v[b], p);
    }
    if (a >= b)
        return contains(v, p);
    if ((orientation & 1) == 0) orientation = ccw(v[0], v[a], v[a + 1]);
    if ((orientation & 1) == 0)
        return contains(v, p);
    if (orientation > 0) {
        swap(a, b);
        swap(la, lb);
    }
    if ((la & 1) == 0 || (lb & 1) == 0)
        return la == ON_SEGMENT || lb == ON_SEGMENT ? ON : OUT;
    if (la > 0 || lb < 0)
        return OUT;
    while (abs(a - b) > 1) {
        int c = (a + b) / 2;
        int val = ccw(v[0], v[c], p);
        (val > 0 ? b : a) = c;
    }
    int res = ccw(v[a], v[b], p);
    if ((res & 1) == 0)
        return res == ON_SEGMENT ? ON : OUT;
    return res < 0 ? IN : OUT;
}

inline geometry_real diameter(const Polygon &v) {
    int n = v.size();
    if (n <= 1) return 0;
    if (n == 2)
        return abs(v[0] - v[1]);
    int i = 0, j = 0;
    for (int k = 0; k < n; ++k) {
        if (v[i] < v[k])
            i = k;
        if (!(v[j] < v[k]))
            j = k;
    }
    Point direction = v[i] - v[j];
    if (all_of(v.begin(), v.end(), [&](Point p) {
            return cross(direction, p - v[j]) == 0;
        })) return abs(direction);
    geometry_real ret = 0;
    int si = i, sj = j;
    while (i != sj || j != si) {
        ret = max(ret, abs(v[i] - v[j]));
        if (cross(v[(i + 1) % n] - v[i], v[(j + 1) % n] - v[j]) < 0.0)
            i = (i + 1) % n;
        else
            j = (j + 1) % n;
    }
    return ret;
}

inline Polygon convexCut(const Polygon &v, Line l) {
    Polygon q;
    int n = v.size();
    Point direction = l.b - l.a;
    double tol = EPS * abs(direction);
    for (int i = 0; i < n; ++i) {
        Point a = v[i], b = v[(i + 1) % n];
        geometry_real side_a = cross(direction, a - l.a), side_b = cross(direction, b - l.a);
        if (side_a >= -tol)
            q.push_back(a);
        if ((side_a > tol && side_b < -tol) || (side_a < -tol && side_b > tol)) {
            q.push_back(a + (b - a) * (side_a / (side_a - side_b)));
        }
    }
    return q;
}

inline geometry_real closest_pair(Polygon &v, int l = 0, int r = -1) {
    if (r == -1) {
        r = v.size();
        sort(v.begin(), v.end());
    }
    assert(0 <= l && l + 2 <= r && r <= int(v.size()));
    Polygon scratch(r - l);
    auto solve = [&](auto &&self, int a, int b) -> geometry_real {
        if (b - a < 2) return numeric_limits<geometry_real>::infinity();
        int mid = a + (b - a) / 2;
        geometry_real p = v[mid].x;
        geometry_real d = min(self(self, a, mid), self(self, mid, b));
        merge(v.begin() + a, v.begin() + mid, v.begin() + mid, v.begin() + b,
              scratch.begin(), sorty);
        copy_n(scratch.begin(), b - a, v.begin() + a);
        int count = 0;
        for (int i = a; i < b; ++i) {
            if (fabs(v[i].x - p) >= d) continue;
            for (int j = count - 1; j >= 0; --j) {
                if (v[i].y - scratch[j].y >= d) break;
                d = min(d, abs(v[i] - scratch[j]));
            }
            scratch[count++] = v[i];
        }
        return d;
    };
    return solve(solve, l, r);
}

/**
 * @brief 幾何ライブラリ(Geometry)
 */

#endif
