#define PROBLEM "https://judge.yosupo.jp/problem/area_of_union_of_rectangles"

#include <algorithm>
#include <cstdint>
#include <vector>

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../geometry/point_set/area_of_union_of_rectangles.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);

    AreaOfUnionOfRectangles<long long> solver;
    for (int i = 0; i < n; ++i) {
        long long l, d, r, u;
        sc.read(l, d, r, u);
        solver.add_rectangle(l, d, r, u);
    }
    pr.puts(solver.solve());
    return 0;
}
