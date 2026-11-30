#define PROBLEM "https://judge.yosupo.jp/problem/count_points_in_triangle"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../geometry/polygon/count_points_in_triangle.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m, q;
    in.read(n);
    vector<IntPoint> a(n);
    for (auto &[x, y] : a) in.read(x, y);
    in.read(m);
    vector<IntPoint> b(m);
    for (auto &[x, y] : b) in.read(x, y);
    CountPointsInTriangle triangles(a, b);
    in.read(q);
    while (q--) {
        int i, j, k;
        in.read(i, j, k);
        out.println(triangles.count(i, j, k));
    }
}
