#define PROBLEM "https://judge.yosupo.jp/problem/tree_diameter"

#include <bits/stdc++.h>
using namespace std;

#include "../tree/structure/diameter_from_edges.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    vector<tuple<int, int, long long>> edges(n - 1);
    for (auto& [a, b, w] : edges) in.read(a, b, w);
    auto [length, path] = tree_diameter_from_edges(n, edges);
    out.puts(length, (int)path.size());
    out.puts(path);
}
