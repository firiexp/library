#define PROBLEM "https://judge.yosupo.jp/problem/vertex_get_range_contour_add_on_tree"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/centroid/range_contour_add.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<long long> values(n);
    for (auto &x : values) in.read(x);
    vector<vector<int>> g(n);
    for (int i = 1; i < n; ++i) {
        int u, v;
        in.read(u, v);
        g[u].push_back(v);
        g[v].push_back(u);
    }
    RangeContourAdd contour(g, values);
    while (q--) {
        int type, v;
        in.read(type, v);
        if (type == 0) {
            int l, r;
            long long x;
            in.read(l, r, x);
            contour.add(v, l, r, x);
        } else {
            out.println(contour.get(v));
        }
    }
}
