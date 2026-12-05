#define STANDALONE

#include <cassert>
#include <cmath>
#include <sstream>
#include <vector>
#include <algorithm>
using namespace std;

constexpr int eval = 1;
#include "../geometry/basic/geometry3d.cpp"
#include "../geometry/basic/geometry3d.cpp"

void check_point(Point3 p, double x, double y, double z) {
    assert(abs(p.x - x) < EPS3 && abs(p.y - y) < EPS3 && abs(p.z - z) < EPS3);
}

int main() {
    check_point(Point3(), 0, 0, 0);
    check_point(Point3(3), 3, 0, 0);
    check_point(Point3(3, -1), 3, -1, 0);
    Point3 a, b;
    istringstream in("1 -2 3  -3 1 3");
    in >> a >> b;
    check_point(a, 1, -2, 3);
    check_point(b, -3, 1, 3);
    check_point(a + b, -2, -1, 6);
    check_point(a - b, 4, -3, 0);
    check_point(a * -2, -2, 4, -6);
    check_point(b / 2, -1.5, 0.5, 1.5);
    Point3 c = a;
    (c += b) *= 2;
    (c /= 2) -= b;
    check_point(c, 1, -2, 3);
    assert(abs(dot(a, b) - 4) < EPS3);
    assert(abs(norm(a - b) - 25) < EPS3);
    assert(abs(abs(a - b) - 5) < EPS3);
    check_point(cross(a, b), -9, -12, -5);
    check_point(cross(b, a), 9, 12, 5);

    const vector<Plane> planes(2);
    assert(planes[0].eval({2, -5, -3}) == -3);
    check_point(crossPoint({2, -5, 3}, {2, -5, 4}, planes[1]), 2, -5, 0);

    const Plane parallel_to_yz({2, 0, 0}, {2, 2, 0}, {2, 0, 3});
    assert(parallel_to_yz.eval({2, 7, -4}) == 0);
    assert(parallel_to_yz.eval({3, 0, 0}) == 6);
    assert(parallel_to_yz.eval({0, 0, 0}) == -12);
    const Plane oblique(2, -1, 3, -6);
    Point3 s(0, 3, 1), t(4, -1, 5);
    check_point(crossPoint(s, t, oblique), 1, 2, 2);
    check_point(crossPoint(t, s, oblique), 1, 2, 2);
    assert(oblique.eval({1, 2, 2}) == 0);
}
