#define PROBLEM "https://judge.yosupo.jp/problem/furthest_pair"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../geometry/point_set/furthest_pair.cpp"

int main() {
    Scanner in;
    Printer out;
    int t;
    in.read(t);
    while (t--) {
        int n;
        in.read(n);
        vector<IntPoint> points(n);
        for (auto &[x, y] : points) in.read(x, y);
        auto [i, j] = furthest_pair(points);
        out.println(i, j);
    }
}
