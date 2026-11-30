#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum"
#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/dynamic_tree/euler_tour_tree.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<long long> values(n);
    in.read(values);
    EulerTourTree tree(values);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        in.read(u, v);
        tree.link(u, v);
    }
    while (q--) {
        int type;
        in.read(type);
        if (type == 0) {
            int u, v, w, x;
            in.read(u, v, w, x);
            tree.cut(u, v);
            tree.link(w, x);
        } else if (type == 1) {
            int v;
            long long x;
            in.read(v, x);
            tree.vertex_add(v, x);
        } else {
            int v, p;
            in.read(v, p);
            out.println(tree.subtree_sum(v, p));
        }
    }
}
