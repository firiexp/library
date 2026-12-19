#define PROBLEM "https://judge.yosupo.jp/problem/staticrmq"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/static_range/static_range_minimum.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, q;
    sc.read(n, q);
    vector<unsigned> a(n);
    sc.read(a);
    StaticRangeMinimum<unsigned> rmq(std::move(a));
    while (q--) {
        unsigned l, r;
        sc.read(l, r);
        pr.puts(rmq.query(l, r));
    }
}
