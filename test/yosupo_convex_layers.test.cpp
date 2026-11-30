#define PROBLEM "https://judge.yosupo.jp/problem/convex_layers"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../geometry/convex/convex_layers.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    vector<IntPoint> points(n);
    for (auto &[x, y] : points) in.read(x, y);
    for (int layer : convex_layers(points)) out.println(layer);
}
