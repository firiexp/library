#define PROBLEM "https://judge.yosupo.jp/problem/chordal_graph_recognition"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/subgraph/chordal_graph.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    vector<pair<int, int>> edges(m);
    for (auto &[u, v] : edges) in.read(u, v);
    auto result = recognize_chordal(n, edges);
    if (result.chordal) {
        out.puts("YES");
        out.puts(result.peo);
    } else {
        out.puts("NO");
        out.puts(result.induced_cycle.size());
        out.puts(result.induced_cycle);
    }
}
