#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_range_contour_sum_on_tree"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/centroid/range_contour_sum.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<long long> values(n);
    for (auto &x : values) in.read(x);
    vector<pair<int, int>> edges(n - 1);
    for (auto &[u, v] : edges) in.read(u, v);
    RangeContourSum solver(edges, values);
    while (q--) {
        int type, v;
        in.read(type, v);
        if (type == 0) {
            long long x;
            in.read(x);
            solver.add(v, x);
        } else {
            int l, r;
            in.read(l, r);
            out.puts(solver.query(v, l, r));
        }
    }
}
