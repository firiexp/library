#define PROBLEM "https://judge.yosupo.jp/problem/jump_on_tree"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../tree/dynamic_tree/link_cut_tree.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    LinkCutTree<> lct(n);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        sc.read(u, v);
        lct.link(u, v);
    }
    while (q--) {
        int u, v, k;
        sc.read(u, v, k);
        pr.puts(lct.jump(u, v, k));
    }
}
