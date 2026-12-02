#define PROBLEM "https://judge.yosupo.jp/problem/euclidean_mst"

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/point_set/euclidean_mst.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    vector<IntPoint> points(n);
    for (auto &p : points) in.read(p.x, p.y);
    for (auto [u, v] : euclidean_mst(points)) out.println(u, v);
}
