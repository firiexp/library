#define PROBLEM "https://judge.yosupo.jp/problem/lca"

#include <bits/stdc++.h>

using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/path/lca.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n, q;
    sc.read(n, q);
    LCA lca(n);
    for (int v = 1; v < n; ++v) {
        int p;
        sc.read(p);
        lca.add_edge(p, v);
    }
    lca.build(0);

    while (q--) {
        int u, v;
        sc.read(u, v);
        pr.println(lca.lca(u, v));
    }
    return 0;
}
