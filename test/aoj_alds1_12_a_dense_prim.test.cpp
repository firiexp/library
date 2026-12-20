#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_12_A"

#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;
#include "../util/basic/fastio.cpp"
#include "../graph/spanning_tree/dense_prim.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n;
    sc.read(n);
    vector<vector<int>> cost(n, vector<int>(n));
    for (auto &row : cost) for (auto &w : row) sc.read(w);
    auto result = dense_prim(cost, -1);
    pr.puts(result.cost);
}
