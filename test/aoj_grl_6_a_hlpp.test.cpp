#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/GRL_6_A"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../flow/max_flow/hlpp.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    HLPP<long long> flow(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        long long capacity;
        sc.read(u, v, capacity);
        flow.add_edge(u, v, capacity);
    }
    pr.println(flow.max_flow(0, n - 1));
}
