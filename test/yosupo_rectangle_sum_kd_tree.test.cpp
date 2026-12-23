#define PROBLEM "https://judge.yosupo.jp/problem/rectangle_sum"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/range_query_2d/kd_tree.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<KDTree<long long>::Point> points(n);
    for (auto &p : points) in.read(p.x, p.y, p.w);
    KDTree<long long> tree(points);
    while (q--) {
        long long l, d, r, u;
        in.read(l, d, r, u);
        out.puts(tree.sum(l, d, r, u));
    }
}
