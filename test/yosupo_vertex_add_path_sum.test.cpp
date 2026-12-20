#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_path_sum"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../tree/path/vertex_add_path_sum.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<long long> values(n);
    in.read(values);
    vector<pair<int, int>> edges(n - 1);
    for (auto &[u, v] : edges) in.read(u, v);
    VertexAddPathSum tree(edges, values);
    while (q--) {
        int t, u;
        in.read(t, u);
        if (t == 0) {
            long long x;
            in.read(x);
            tree.add(u, x);
        } else {
            int v;
            in.read(v);
            out.puts(tree.query(u, v));
        }
    }
}
