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
    vector<pair<int, int>> edges(n - 1);
    for (auto &[u, v] : edges) in.read(u, v);
    RangeContourAdd contour(edges, move(values));
    while (q--) {
        int type, v;
        in.read(type, v);
        if (type == 0) {
            int l, r;
            long long x;
            in.read(l, r, x);
            contour.add(v, l, r, x);
        } else {
            out.puts(contour.get(v));
        }
    }
}
