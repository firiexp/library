#define PROBLEM "https://judge.yosupo.jp/problem/frequency_table_of_tree_distance"

#include <bits/stdc++.h>

using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/centroid/frequency_table_of_tree_distance.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    vector<pair<int, int>> edges(n - 1);
    for (auto &[u, v] : edges) sc.read(u, v);

    auto ans = frequency_table_of_tree_distance(n, edges);
    for (int d = 1; d < n; ++d) {
        if (d != 1) pr.print(' ');
        pr.print(ans[d]);
    }
    pr.puts();
    return 0;
}
