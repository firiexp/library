#define PROBLEM "https://judge.yosupo.jp/problem/counting_c4"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/subgraph/count_c4.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    vector<pair<int, int>> edges(m);
    in.read(edges);
    out.puts(count_c4_per_edge(n, edges));
}
