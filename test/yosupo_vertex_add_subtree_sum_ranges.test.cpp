#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_subtree_sum"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

#include "../util/basic/fastio.cpp"
#include "../datastructure/segmenttree/binaryindexedtree.cpp"
#include "../tree/subtree/subtree_ranges.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<ll> a(n);
    sc.read(a);
    vector<int> parent(n, -1);
    for (int v = 1; v < n; ++v) sc.read(parent[v]);
    auto ranges = subtree_ranges(parent);
    vector<ll> init(n);
    for (int v = 0; v < n; ++v) init[ranges[v].first] = a[v];
    BIT<ll> bit(init);
    while (q--) {
        int t, v;
        sc.read(t, v);
        auto [l, r] = ranges[v];
        if (t == 0) {
            ll x;
            sc.read(x);
            bit.add(l, x);
        } else {
            pr.puts(bit.sum(l, r));
        }
    }
}
