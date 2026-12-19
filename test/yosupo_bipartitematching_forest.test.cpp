#define PROBLEM "https://judge.yosupo.jp/problem/bipartitematching"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/matching/bipartite_matching_forest.cpp"

int main() {
    Scanner sc;
    Printer out;
    int l, r, m;
    sc.read(l, r, m);
    vector<pair<int, int>> edges(m);
    for (auto& [a, b] : edges) sc.read(a, b);
    auto match = bipartite_matching_forest(l, r, edges);
    out.puts(l - int(count(match.begin(), match.end(), -1)));
    for (int i = 0; i < l; ++i) {
        if (match[i] != -1) out.puts(i, match[i]);
    }
}
