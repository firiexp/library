#define PROBLEM "https://judge.yosupo.jp/problem/lca"

#include <bits/stdc++.h>
using namespace std;

#include "../tree/path/schieber_vishkin.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n, q);
    vector<int> parent(n, -1);
    for (int v = 1; v < n; ++v) in.read(parent[v]);
    SchieberVishkinLCA index(parent);
    while (q--) {
        int u, v;
        in.read(u, v);
        out.puts(index.lca(u, v));
    }
}
