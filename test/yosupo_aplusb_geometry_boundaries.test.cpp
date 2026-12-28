#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../geometry/basic/geometry.cpp"
#include "../geometry/point_set/area_of_union_of_rectangles.cpp"
#include "../graph/spanning_tree/manhattanmst.cpp"

inline void reflection_check() {
    vector<Segment> segments(2);
    vector<Line> lines(1);
    vector<Circle> circles(1);
    assert(abs(segments[0].a) == 0 && abs(segments[0].b) == 0);
    assert(abs(circles[0].c) == 0 && circles[0].r == 0);
    assert(abs(reflect(lines[0], {2, 3}) - Point(2, -3)) < EPS);
    segments[0] = {{1, 2}, {2, 3}};
    segments[1] = {{0, 0}, {-1, 1}};
    lines[0] = {segments[0].b, segments[0].a};
    Point p = {5, 2};
    Point expected = {1, 6};
    assert(abs(reflect(segments[0], p) - expected) < EPS);
    assert(abs(reflect(lines[0], p) - expected) < EPS);
    assert(abs(reflect(lines[0], expected) - p) < EPS);
    assert(abs(crossPoint(lines[0], Line(segments[0].a, segments[0].b)) - segments[0].a) < EPS);
    assert(is_orthogonal(segments[0], segments[1]) && !is_parallel(segments[0], segments[1]));
    assert(is_parallel(segments[0], segments[0]) && !is_orthogonal(segments[0], segments[0]));
    assert(real(complex<double>(2, 3)) == 2);
}

inline void hull_check() {
    auto check = [](Polygon input, const Polygon &expected) {
        auto actual = convex_hull(input);
        assert(actual.size() == expected.size());
        for (int i = 0; i < int(actual.size()); ++i)
            assert(actual[i].x == expected[i].x && actual[i].y == expected[i].y);
    };
    check({}, {});
    check({Point(1, 2)}, {Point(1, 2)});
    check({Point(2, 3), Point(-1, 0)}, {Point(-1, 0), Point(2, 3)});
    check({Point(0, 0), Point(1, 0), Point(2, 0)},
          {Point(0, 0), Point(1, 0), Point(2, 0)});
    check({Point(0, 1), Point(2, -1), Point(-2, 3), Point(1, 0)},
          {Point(2, -1), Point(1, 0), Point(0, 1), Point(-2, 3)});
    check({Point(0, 0), Point(1, 0), Point(2, -1e-12)},
          {Point(2, -1e-12), Point(1, 0), Point(0, 0)});
    Polygon triangle{Point(0, 0), Point(2, 0), Point(0, 2)};
    check({triangle[2], triangle[0], triangle[1]}, triangle);
    Polygon boundary{Point(0, 0), Point(1, 0), Point(2, 0), Point(2, 1),
                     Point(2, 2), Point(1, 2), Point(0, 2), Point(0, 1)};
    Polygon input = boundary;
    input.push_back(Point(1, 1));
    mt19937 rng(47);
    for (int i = 0; i < 20; ++i) {
        shuffle(input.begin(), input.end(), rng);
        check(input, boundary);
    }
}

inline void circle_polygon_area_check() {
    const long double pi_ref = acosl(-1);
    for (double r : {1e-6, 1.0, 2e6, 1e8}) {
        Point center(3 * r, -2 * r);
        auto check = [&](const Polygon &vertices, long double expected) {
            for (int pose = 0; pose < 2; ++pose) {
                Polygon polygon = vertices;
                Point origin;
                if (pose == 1) {
                    origin = center;
                    for (Point &p : polygon)
                        p = origin + Point(3 * p.x - 4 * p.y, 4 * p.x + 3 * p.y) / 5;
                }
                Circle circle(origin, r);
                assert(fabsl(area(circle, polygon) - expected) <= 1e-13L * r * r);
                reverse(polygon.begin(), polygon.end());
                assert(fabsl(area(circle, polygon) + expected) <= 1e-13L * r * r);
            }
        };
        check({Point(r, 0), Point(0, r), Point(-r, 0), Point(0, -r)}, 2.0L * r * r);
        check({Point(-2 * r, -2 * r), Point(2 * r, -2 * r), Point(2 * r, 2 * r), Point(-2 * r, 2 * r)},
              pi_ref * r * r);
        check({Point(r, -r), Point(2 * r, -r), Point(2 * r, r), Point(r, r)}, 0);
        double rise = r / 1e8;
        long double h = rise / (2 * hypotl(1, rise / (4.0L * r)));
        long double cap = static_cast<long double>(r) * r * acosl(h / r) - h * sqrtl((r - h) * (r + h));
        check({Point(-2 * r, 0), Point(2 * r, rise), Point(0, 2 * r), Point(0, 2 * r)}, cap);
    }
}

inline void polygon_ray_check() {
    Polygon pentagon{Point(0, -5), Point(10, -5), Point(12, 0), Point(10, 5), Point(0, 5)};
    for (int order = 0; order < 2; ++order) {
        for (double y : {-EPS, 0.0, EPS}) {
            assert(contains(pentagon, Point(5, y)) == 2);
            assert(contains(pentagon, Point(13, y)) == 0);
        }
        assert(contains(pentagon, Point(12, 0)) == 1);
        reverse(pentagon.begin(), pentagon.end());
    }
    for (double side : {1e-6, 1.0, 1e6}) {
        Polygon square{Point(), Point(side, 0), Point(side, side), Point(0, side)};
        assert(contains(square, Point(2 * side, 0)) == 0);
        assert(contains(square, Point(side / 2, -EPS)) == 1);
        assert(contains(square, Point(side / 2, -2 * EPS)) == 0);
        assert(contains(square, Point(side / 2, 2 * EPS)) == 2);
        assert(contains(square, Point(-0.8 * EPS, -0.8 * EPS)) == 0);
    }
}

inline void segment_distance_boundary_check() {
    for (double length : {1e-12, 9e-6, 1.0}) {
        Segment s(Point(), Point(length, 0));
        for (int order = 0; order < 2; ++order) {
            assert(distance(s, s.a) == 0 && distance(s, s.b) == 0);
            assert(fabs(distance(s, Point(length / 2, length / 3)) - length / 3) < 1e-14 * length);
            assert(fabs(distance(s, Point(2 * length, length)) - hypot(length, length)) < 1e-14 * length);
            swap(s.a, s.b);
        }
    }
    Segment short_edge(Point(), Point(9e-6, 0));
    auto hit = crossPoint(Circle(Point(), 9e-6), short_edge);
    assert(hit.size() == 1 && abs(hit[0] - short_edge.b) < 1e-19);
    auto check = [](Segment s, Point p, bool expected) {
        Segment point(p, p);
        assert(intersect(s, point) == expected && intersect(point, s) == expected);
    };
    Segment diagonal(Point(-1, -1), Point(1, 1));
    check(diagonal, Point(), true);
    check(diagonal, diagonal.a, true);
    check(diagonal, Point(0, 0.01), false);
    check(diagonal, Point(2, 2), false);
    check(Segment(Point(), Point()), Point(), true);
    check(Segment(Point(), Point()), Point(0, 1), false);
    assert(distance(Segment(Point(), Point()), Point(3, 4)) == 5);
}

inline void scaled_circle_tangent_check() {
    for (double scale : {1e-12, 1e-6, 1.0}) {
        auto check = [&](double separation, double radius, int expected) {
            Circle a(Point(), scale), b(Point(separation * scale, 0), radius * scale);
            for (int order = 0; order < 2; ++order) {
                auto lines = tangent(a, b);
                assert(int(lines.size()) == expected);
                vector<Point> contacts;
                for (Line l : lines) {
                    assert(abs(l.b - l.a) > 0);
                    assert(fabs(distance(l, a.c) - a.r) < 1e-13 * scale);
                    assert(fabs(distance(l, b.c) - b.r) < 1e-13 * scale);
                    for (Point other : contacts) assert(abs(l.a - other) > 1e-7 * scale);
                    contacts.push_back(l.a);
                }
                swap(a, b);
            }
        };
        check(5, 1, 4);
        check(1.5, 0.5, 3);
        check(1, 0.5, 2);
        check(0.5, 0.5, 1);
        check(0.1, 0.5, 0);
        check(0, 1, 0);
    }
}

inline void segment_cross_point_check() {
    auto check = [](Segment s, Segment t) {
        for (Segment first : {s, Segment(s.b, s.a)}) {
            for (Segment second : {t, Segment(t.b, t.a)}) {
                for (Point p : {crossPoint(first, second), crossPoint(second, first)}) {
                    assert(distance(first, p) < EPS);
                    assert(distance(second, p) < EPS);
                }
            }
        }
    };
    check(Segment(Point(1, 0), Point(2, 0)), Segment(Point(0, 0), Point(1, 0)));
    check(Segment(Point(-1e16, 0), Point(0, 0)), Segment(Point(1, 0), Point(0, 0)));
    check(Segment(Point(0, 4), Point(3, 1)), Segment(Point(2, 2), Point(4, 0)));
    check(Segment(Point(1, -1), Point(1, 4)), Segment(Point(1, 0), Point(1, 2)));
    check(Segment(Point(-1, 1), Point(1, -1)), Segment(Point(0, 0), Point(0, 0)));
    check(Segment(Point(0, 0), Point(3, 3)), Segment(Point(0, 3), Point(3, 0)));
    check(Segment(Point(0, 0), Point(0, 1)), Segment(Point(-1e-12, 0.5), Point(1e-12, 0.5)));
}

inline void circle_segment_check() {
    Circle c(Point(), 1e8);
    Point end(1e8, 3e8), hit = end / sqrt(10.0);
    auto check = [&](Segment s, Polygon expected) {
        for (int order = 0; order < 2; ++order) {
            auto points = crossPoint(c, s);
            assert(points.size() == expected.size());
            for (size_t i = 0; i < points.size(); ++i)
                assert(abs(points[i] - expected[i]) < 1e-6);
            swap(s.a, s.b);
            reverse(expected.begin(), expected.end());
        }
    };
    check({Point(), end}, {hit});
    check({end * -1, end}, {hit * -1, hit});
    check({{1e8, 0}, {1e8, 1e8}}, {{1e8, 0}});
    check({end, end * 2}, {});
    check({{1e8, 0}, {1e8, 0}}, {});
}

inline void circle_line_check() {
    Circle c(Point(), 1);
    assert(crossPoint(c, Line(Point(0, 2), Point(1, 2))).empty());
    Line tangent_line(Point(-1, 2), Point(3, -1));
    auto touch = crossPoint(c, tangent_line);
    assert(touch.size() == 1 && abs(touch[0] - Point(0.6, 0.8)) < EPS);
    double y = 0.1 + EPS / 2;
    auto near_touch = crossPoint(Circle(Point(), 0.1), Line(Point(0, y), Point(1, y)));
    assert(near_touch.size() == 1 && abs(near_touch[0] - Point(0, 0.1)) < EPS);
    Line secant(Point(4, 3), Point(-4, -3));
    auto points = crossPoint(c, secant);
    assert(points.size() == 2);
    assert(abs(points[0] - Point(0.8, 0.6)) < EPS);
    assert(abs(points[1] - Point(-0.8, -0.6)) < EPS);
    Point direction(5, 13), far = direction * 1e6;
    auto diameter = crossPoint(c, Line(far, far + direction));
    assert(diameter.size() == 2 && abs(diameter[0] + diameter[1]) < EPS);
    auto segment = crossPoint(c, Segment(Point(), secant.a));
    assert(segment.size() == 1 && abs(segment[0] - points[0]) < EPS);
    Polygon right_half{Point(0, -2), Point(2, -2), Point(2, 2), Point(0, 2)};
    assert(fabs(area(c, right_half) - pi / 2) < EPS);
}

inline void circle_pair_check() {
    auto check = [](Circle a, Circle b, Polygon expected, double overlap) {
        for (int order = 0; order < 2; ++order) {
            auto points = crossPoint(a, b);
            assert(points.size() == expected.size());
            for (Point target : expected) {
                assert(count_if(points.begin(), points.end(), [&](Point p) {
                    return abs(p - target) < EPS;
                }) == 1);
            }
            for (Point p : points) {
                assert(fabs(abs(p - a.c) - a.r) < EPS);
                assert(fabs(abs(p - b.c) - b.r) < EPS);
            }
            assert(fabs(area(a, b) - overlap) <= 1e-12 * max(1.0, overlap));
            swap(a, b);
        }
    };
    Circle unit(Point(), 1);
    check(unit, Circle(Point(0.3, 0), 0.7), {Point(1, 0)}, pi * 0.7 * 0.7);
    check(Circle(Point(1, 2), 3), Circle(Point(4, 6), 2), {Point(2.8, 4.4)}, 0);
    check(unit, Circle(Point(3, 0), 1), {}, 0);
    check(unit, Circle(Point(0.2, 0.3), 0.5), {}, pi / 4);
    check(unit, Circle(Point(), 0.5), {}, pi / 4);
    check(unit, unit, {}, pi);
    Circle point(Point(3, -2), 0);
    check(point, point, {point.c}, 0);
    check(unit, Circle(Point(1, 0), 1), {Point(0.5, sqrt(0.75)), Point(0.5, -sqrt(0.75))},
          2 * pi / 3 - sqrt(0.75));
    check(Circle(Point(), 5), Circle(Point(4, 0), 3), {Point(4, -3), Point(4, 3)},
          9 * pi / 2 + 25 * atan2(3.0, 4.0) - 12);
    check(unit, Circle(Point(1e8, 0), 1e8), {Point(5e-9, 1), Point(5e-9, -1)}, pi / 2 - 1.0 / 3e8);
    check(unit, Circle(Point(1e-12, 0), 1), {Point(5e-13, 1), Point(5e-13, -1)}, pi - 2e-12);
    check(unit, Circle(Point(EPS, 0), 1), {Point(EPS / 2, 1), Point(EPS / 2, -1)}, pi - 2 * EPS);
    Circle large(Point(), 100000);
    check(large, Circle(Point(nextafter(99999.9, 1e9), 0), 0.1), {Point(100000, 0)}, pi * 0.01);
}

inline void circle_circle_tangent_check() {
    const Circle small({3, 0}, 1), large({0, 0}, 2);
    for (auto lines : {tangent(small, large), tangent(large, small)}) {
        assert(lines.size() == 3);
        int shared = 0;
        for (auto l : lines) {
            assert(fabs(abs(l.a - large.c) - large.r) < EPS);
            assert(fabs(distance(l, large.c) - large.r) < EPS);
            assert(fabs(distance(l, small.c) - small.r) < EPS);
            if (abs(l.a - Point(2, 0)) < EPS) {
                ++shared;
                assert(abs(l.b - l.a) > EPS);
            } else {
                assert(fabs(abs(l.b - small.c) - small.r) < EPS);
            }
        }
        assert(shared == 1);
    }
}

inline void circle_point_tangent_check() {
    Circle c(Point(), sqrt(2.0));
    assert(tangent(c, c.c).empty());
    assert(tangent(c, Point(0.5, 1)).empty());
    Point on(1, 1);
    auto touch = tangent(c, on);
    assert(touch.size() == 1 && abs(touch[0] - on) < EPS);
    Circle unit(Point(1, -2), 1);
    Point p(2, -1);
    auto points = tangent(unit, p);
    assert(points.size() == 2 && abs(points[0] - points[1]) > EPS);
    for (Point q : points) {
        assert(fabs(abs(q - unit.c) - unit.r) < EPS);
        assert(fabs(dot(p - q, q - unit.c)) < EPS);
    }
    points = tangent(unit, Point(1e12, -2));
    assert(points.size() == 2);
    assert(abs(points[0] - Point(1, -1)) < EPS);
    assert(abs(points[1] - Point(1, -3)) < EPS);
}

inline void diameter_check() {
    Polygon triangle{{0, 0}, {2, 0}, {2, 0}, {0, 1}};
    for (int t = 0; t < 4; ++t) {
        assert(diameter(triangle) == sqrt(5.0));
        rotate(triangle.begin(), triangle.begin() + 1, triangle.end());
    }
    mt19937 rng(111);
    auto check = [&](Polygon points) {
        double expected = 0;
        for (auto a : points) for (auto b : points) expected = max(expected, abs(a - b));
        for (int repeat = 0; repeat < 3; ++repeat) {
            shuffle(points.begin(), points.end(), rng);
            auto hull = convex_hull(points);
            for (int start = 0; start < max(1, int(hull.size())); ++start) {
                assert(fabs(diameter(hull) - expected) <= 1e-9 * max(1.0, expected));
                if (!hull.empty()) rotate(hull.begin(), hull.begin() + 1, hull.end());
            }
        }
    };
    for (int mask = 0; mask < (1 << 9); ++mask) {
        Polygon points;
        for (int i = 0; i < 9; ++i)
            if (mask >> i & 1) points.emplace_back(i % 3, i / 3);
        check(points);
    }
    check({Point(-7, 4), Point(-2, 4), Point(0, 4), Point(9, 4)});
    check({Point(4, -7), Point(4, -2), Point(4, 0), Point(4, 9)});
    check({Point(-7, -10.5), Point(-2, -3), Point(0, 0), Point(9, 13.5)});
    check({Point(0, 0), Point(1, 0), Point(2, 0), Point(2, 1e-8), Point(0, 1e-8)});
    for (int tc = 0; tc < 300; ++tc) {
        set<pair<int, int>> distinct;
        for (int i = 0; i < 30; ++i) distinct.emplace(int(rng() % 101) - 50, int(rng() % 101) - 50);
        Polygon points;
        for (auto [x, y] : distinct) points.emplace_back(x, y);
        check(points);
    }
}

inline void direction_scale_check() {
    for (double s : {1e-6, 1.0}) {
        Segment base(Point(), Point(s, 0)), parallel({0, s / 2}, {s, s / 2});
        assert(is_parallel(base, parallel) && !is_orthogonal(base, parallel));
        assert(!intersect(base, parallel));
        assert(fabs(distance(base, parallel) - s / 2) < EPS * s);
        Polygon square{{0, 0}, {s, 0}, {s, s}, {0, s}};
        Polygon left{{0, 0}, {s / 2, 0}, {s / 2, s}, {0, s}};
        for (double k : {1e-6, 1.0, 1e6}) {
            for (double slope : {EPS / 2, EPS * 2}) {
                assert(is_parallel(base, Segment(Point(), {k, k * slope})) == (slope < EPS));
                assert(is_orthogonal(base, Segment(Point(), {k * slope, k})) == (slope < EPS));
                assert(intersect(Segment({0, slope}, {s, slope}), Line(Point(), {k, 0})) == (slope < EPS));
            }
            Segment vertical({s / 2, -k * s}, {s / 2, k * s});
            assert(!is_parallel(base, vertical) && is_orthogonal(base, vertical));
            assert(intersect(base, vertical));
            Line x(base.a, base.b), y(vertical.a, vertical.b);
            assert(intersect(base, y) && !intersect(parallel, x));
            for (Point p : {crossPoint(x, y), crossPoint(y, x), crossPoint(base, vertical)}) {
                assert(abs(p - Point(s / 2, 0)) < EPS * s);
                assert(distance(x, p) < EPS * s && distance(y, p) < EPS * s);
            }
            auto cut = convexCut(square, y);
            assert(cut.size() == left.size());
            for (size_t i = 0; i < cut.size(); ++i)
                assert(abs(cut[i] - left[i]) < EPS * s);
            assert(fabs(area(cut) / area(square) - 0.5) < EPS);
        }
    }
}

inline void convex_cut_check() {
    auto check = [](const Polygon &polygon, Line line, const Polygon &expected) {
        auto cut = convexCut(polygon, line);
        assert(cut.size() == expected.size());
        for (size_t i = 0; i < expected.size(); ++i)
            assert(abs(cut[i] - expected[i]) < EPS);
        return cut;
    };
    const Polygon square{Point(0, 0), Point(2, 0), Point(2, 2), Point(0, 2)};
    for (int k : {1, 2}) {
        auto cut = check(square, Line(square[0], Point(k, k)), {square[0], square[2], square[3]});
        assert(fabs(diameter(cut) - sqrt(8.0)) < EPS);
    }
    Line bottom(Point(1, 0), Point(2, 0));
    check(square, bottom, square);
    check(square, Line(bottom.b, bottom.a), {square[0], square[1]});
    check(square, Line(Point(2, -2), Point(1, -1)), {square[0]});
    check(square, Line(Point(1, 0), Point(1, 1)), {square[0], Point(1, 0), Point(1, 2), square[3]});
    check({}, bottom, {});
    check({square[0]}, bottom, {square[0]});
    check({square[3]}, bottom, {square[3]});
    check({Point(0, -1)}, bottom, {});
}

inline void polygon_read_check() {
    const Polygon polygon{{0, 0}, {4, 0}, {4, 3}, {0, 3}};
    const auto original = polygon;
    const Circle disk({0, 0}, 8);
    assert(area(disk, polygon) == 12 && area(disk, Polygon(polygon)) == 12);
    assert(contains_convex(polygon, {1, 1}) == 2 && contains_convex(Polygon(polygon), {4, 1}) == 1);
    assert(area(polygon) == 12 && is_convex(polygon));
    assert(contains(polygon, Point(1, 1)) == 2);
    assert(contains(polygon, Point(4, 1)) == 1);
    assert(contains(polygon, Point(5, 1)) == 0);
    assert(diameter(polygon) == 5);
    auto cut = convexCut(polygon, Line(Point(2, -1), Point(2, 4)));
    assert(cut.size() == 4 && area(cut) == 6);
    assert(is_convex(cut) && contains(cut, Point(3, 1)) == 0);
    assert(area(Polygon(polygon)) == 12);
    assert(is_convex(Polygon(polygon)));
    assert(contains(Polygon(polygon), Point(1, 1)) == 2);
    assert(diameter(Polygon(polygon)) == 5);
    assert(area(convexCut(Polygon(polygon), Line(Point(2, -1), Point(2, 4)))) == 6);
    assert(polygon.size() == original.size());
    for (int i = 0; i < int(polygon.size()); ++i)
        assert(polygon[i].x == original[i].x && polygon[i].y == original[i].y);
}

inline void contains_convex_check() {
    Polygon empty;
    assert(contains_convex(empty, Point(0, 0)) == 0);
    auto check = [](Polygon polygon) {
        for (int direction = 0; direction < 2; ++direction) {
            for (int start = 0; start < int(polygon.size()); ++start) {
                for (int x = -6; x <= 10; ++x) for (int y = -6; y <= 10; ++y) {
                    Point p(x * 0.5, y * 0.5);
                    assert(contains_convex(polygon, p) == contains(polygon, p));
                }
                rotate(polygon.begin(), polygon.begin() + 1, polygon.end());
            }
            reverse(polygon.begin(), polygon.end());
        }
    };
    check({Point(0, 0)});
    check({Point(0, 0), Point(1, 0)});
    check({Point(0, 0), Point(1, 0), Point(2, 0), Point(3, 0)});
    check({Point(0, 0), Point(1, 0), Point(1, 1), Point(0, 1)});
    check({Point(0, 0), Point(4, 0), Point(0, 4)});
    check({Point(0, 0), Point(1, 0), Point(2, 0), Point(2, 1),
           Point(2, 2), Point(1, 2), Point(0, 2), Point(0, 1)});
    mt19937 rng(16);
    for (int tc = 0; tc < 100; ++tc) {
        set<pair<int, int>> points;
        for (int i = 0; i < 10; ++i) points.emplace(int(rng() % 9) - 2, int(rng() % 9) - 2);
        Polygon input;
        for (auto [x, y] : points) input.emplace_back(x, y);
        check(convex_hull(input));
    }
}

template<class Coord, class Area>
inline void check_rectangle_area(const vector<array<Coord, 4>> &rectangles) {
    AreaOfUnionOfRectangles<Coord, Area> solver;
    vector<Coord> xs, ys;
    for (auto [l, d, r, u] : rectangles) {
        solver.add_rectangle(l, d, r, u);
        xs.push_back(l);
        xs.push_back(r);
        ys.push_back(d);
        ys.push_back(u);
    }
    sort(xs.begin(), xs.end());
    sort(ys.begin(), ys.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    ys.erase(unique(ys.begin(), ys.end()), ys.end());
    Area expected = 0;
    for (int i = 1; i < int(xs.size()); ++i) for (int j = 1; j < int(ys.size()); ++j) {
        for (auto [l, d, r, u] : rectangles) {
            if (l <= xs[i - 1] && xs[i] <= r && d <= ys[j - 1] && ys[j] <= u) {
                expected += (Area(xs[i]) - Area(xs[i - 1])) * (Area(ys[j]) - Area(ys[j - 1]));
                break;
            }
        }
    }
    assert(solver.solve() == expected);
    assert(solver.solve() == expected);
}

inline void rectangle_check() {
    auto check = check_rectangle_area<int, long long>;
    check({});
    check({{-2000000000, 0, 2000000000, 1}});
    check({{0, -2000000000, 1, 2000000000}});
    check({{-2000000000, -3, 1, 4}, {-1, -2, 2000000000, 5}, {-5, 0, 5, 0}});
    check({{0, 0, 4, 8}, {1, 2, 6, 6}, {1, 2, 6, 6}, {2, 3, 5, 5},
           {4, -2, 7, 2}, {4, 6, 7, 8}, {6, 2, 7, 6}});
    AreaOfUnionOfRectangles<long long, __int128_t> wide;
    const __int128_t span = (__int128_t)LLONG_MAX - LLONG_MIN;
    wide.add_rectangle(LLONG_MIN, 0, LLONG_MAX, 1);
    assert(wide.solve() == span);
    wide.add_rectangle(-1, LLONG_MIN, 1, LLONG_MAX);
    assert(wide.solve() == 3 * span - 2);
    mt19937 rng(17);
    const vector<int> coords{-2000000000, -7, -1, 0, 1, 7, 2000000000};
    for (int tc = 0; tc < 300; ++tc) {
        vector<array<int, 4>> rectangles;
        for (int j = 0; j < 8; ++j) {
            int l = coords[rng() % coords.size()], r = coords[rng() % coords.size()];
            int d = int(rng() % 11) - 5, u = int(rng() % 11) - 5;
            if (l > r) swap(l, r);
            if (d > u) swap(d, u);
            rectangles.push_back({l, d, r, u});
        }
        check(rectangles);
    }
}

inline void rectangle_sort_and_storage_check() {
    for (int n : {1, 100, 1000, 2047, 2048, 2049}) {
        vector<array<int, 4>> signed_rectangles(n, {INT_MIN, INT_MIN, INT_MIN + 1, INT_MAX});
        signed_rectangles.back() = {INT_MAX - 1, -1, INT_MAX, 1};
        check_rectangle_area<int, long long>(signed_rectangles);

        vector<array<long long, 4>> wide_rectangles(n, {LLONG_MIN, -1, 0, 1});
        wide_rectangles.back() = {-1, -2, LLONG_MAX, 2};
        check_rectangle_area<long long, __int128_t>(wide_rectangles);

        vector<array<double, 4>> fractional(n, {-1.5, -0.25, 1.125, 0.75});
        fractional.back() = {0.75, -2.5, 2.25, 0.125};
        check_rectangle_area<double, long double>(fractional);
    }

    check_rectangle_area<unsigned long long, unsigned long long>(
        {{ULLONG_MAX - 10, ULLONG_MAX - 13, ULLONG_MAX, ULLONG_MAX - 3},
         {ULLONG_MAX - 5, ULLONG_MAX - 9, ULLONG_MAX - 3, ULLONG_MAX}});
    check_rectangle_area<int, int>({{-6, -7, 2, 1}, {-3, -1, 3, 4}});

    mt19937 rng(717);
    vector<array<int, 4>> repeated;
    for (int i = 0; i < 5000; ++i) {
        int x = int(rng() % 31) - 15;
        int y = int(rng() % 31) - 15;
        repeated.push_back({x, y, x + int(rng() % 3) + 1, y + int(rng() % 3) + 1});
    }
    check_rectangle_area<int, long long>(repeated);
    for (int n : {1023, 1024, 1025, 8192}) {
        AreaOfUnionOfRectangles<long long> aligned, nested;
        for (int i = n - 1; i >= 0; --i) {
            long long x = LLONG_MIN + 5LL * i, y = LLONG_MAX - 5LL * i;
            aligned.add_rectangle(x, y - 4, x + 5, y);
            nested.add_rectangle(-i - 1, -i - 1, i + 1, i + 1);
        }
        assert(aligned.solve() == 20LL * n);
        assert(nested.solve() == 4LL * n * n);
    }
    for (long long width : {4294967295LL, 4294967296LL}) {
        AreaOfUnionOfRectangles<long long> solver;
        for (int i = 0; i < 2000; ++i) solver.add_rectangle(LLONG_MIN, i, LLONG_MIN + width, i + 1);
        assert(solver.solve() == width * 2000);
    }

    AreaOfUnionOfRectangles<long long, __int128_t> strips;
    constexpr int n = 250000;
    for (int i = 0; i < n; ++i) {
        long long x = (n - i) * 4000000000LL;
        long long y = i - n / 2;
        strips.add_rectangle(x, y, x + 3, y + 2);
        strips.add_rectangle(x + 1, y + 1, x + 4, y + 3);
    }
    assert(strips.solve() == 10LL * n);
}

inline long long prim(const vector<vector<long long>> &g) {
    int n = g.size();
    if (n == 0) return 0;
    vector<long long> distance(n, LLONG_MAX);
    vector<bool> used(n);
    distance[0] = 0;
    long long result = 0;
    for (int i = 0; i < n; ++i) {
        int v = -1;
        for (int u = 0; u < n; ++u)
            if (!used[u] && (v == -1 || distance[u] < distance[v])) v = u;
        assert(v != -1 && distance[v] != LLONG_MAX);
        used[v] = true;
        result += distance[v];
        for (int u = 0; u < n; ++u) distance[u] = min(distance[u], g[v][u]);
    }
    return result;
}

inline void manhattan_check() {
    auto check = [](const auto &x, const auto &y) {
        int n = x.size();
        auto edges = manhattan_mst(x, y);
        assert(edges.size() <= 4 * x.size());
        vector<vector<long long>> complete(n, vector<long long>(n));
        auto sparse = vector<vector<long long>>(n, vector<long long>(n, LLONG_MAX));
        for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v)
            complete[u][v] = abs(x[u] - x[v]) + abs(y[u] - y[v]);
        for (auto [u, v] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            sparse[u][v] = sparse[v][u] = complete[u][v];
        }
        auto [cost, tree] = manhattan_mst_tree(x, y);
        assert(int(tree.size()) == max(0, n - 1));
        UnionFind uf(n);
        long long sum = 0;
        for (auto [u, v] : tree) {
            assert(0 <= u && u < n && 0 <= v && v < n);
            auto result = uf.unite(u, v);
            assert(result);
            sum += complete[u][v];
        }
        assert(sum == cost && cost == prim(complete) && cost == prim(sparse));
    };
    check(vector<signed char>{100, -100, 100}, vector<signed char>{-110, 110, -100});
    auto far = manhattan_mst_tree(vector<int>{INT_MAX, INT_MIN}, vector<int>{0, 0});
    assert(far.first == 4294967295LL && far.second.size() == 1);
    auto wide = manhattan_mst_tree<__int128_t>(vector<long long>{LLONG_MIN, LLONG_MAX},
                                              vector<long long>{0, 0});
    assert(wide.first == __int128_t(LLONG_MAX) - LLONG_MIN && wide.second.size() == 1);
    for (int n : {511, 512, 513}) {
        vector<int> x(n), y(n);
        for (int i = 0; i < n; ++i) {
            x[i] = (i * 197) % 13 - 6;
            y[i] = (i * 379) % 1000 - 500;
        }
        check(x, y);
    }
    for (int mask = 0; mask < 1024; ++mask) {
        vector<long long> x(5), y(5);
        for (int i = 0; i < 5; ++i) {
            x[i] = (mask >> (2 * i)) & 1;
            y[i] = (mask >> (2 * i + 1)) & 1;
        }
        check(x, y);
    }
    mt19937 rng(37);
    for (int n = 0; n <= 35; ++n) for (int tc = 0; tc < 30; ++tc) {
        vector<long long> x(n), y(n);
        for (int i = 0; i < n; ++i) {
            x[i] = int(rng() % 11) - 5;
            y[i] = tc == 0 ? -x[i] : int(rng() % 11) - 5;
            if (tc == 1) x[i] = y[i] = 0;
        }
        check(x, y);
    }
}

inline void translated_area_check() {
    auto check = [](const vector<pair<long long, long long>> &vertices) {
        for (long long t : {0LL, 100000000LL, 1000000000LL, -1000000000LL}) {
            Polygon polygon;
            long long twice = 0;
            for (size_t i = 0; i < vertices.size(); ++i) {
                auto [x, y] = vertices[i];
                auto [u, v] = vertices[(i + 1) % vertices.size()];
                twice += x * v - y * u;
                polygon.emplace_back(x + t, y + t);
            }
            assert(area(polygon) == twice / 2.0);
            reverse(polygon.begin(), polygon.end());
            assert(area(polygon) == -twice / 2.0);
        }
    };
    check({});
    check({{1, 1}});
    check({{0, 0}, {1, 2}});
    check({{0, 0}, {1, 2}, {2, 4}});
    check({{0, 0}, {1, 0}, {1, 1}, {0, 1}});
    check({{0, 0}, {5, 0}, {5, 4}, {2, 1}, {0, 4}});
}

int main() {
    translated_area_check();
    reflection_check();
    hull_check();
    segment_cross_point_check();
    circle_segment_check();
    circle_line_check();
    circle_pair_check();
    circle_circle_tangent_check();
    circle_point_tangent_check();
    diameter_check();
    direction_scale_check();
    convex_cut_check();
    polygon_read_check();
    contains_convex_check();
    circle_polygon_area_check();
    polygon_ray_check();
    segment_distance_boundary_check();
    scaled_circle_tangent_check();
    rectangle_check();
    rectangle_sort_and_storage_check();
    manhattan_check();
}
