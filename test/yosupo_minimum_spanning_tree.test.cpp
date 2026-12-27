#define PROBLEM "https://judge.yosupo.jp/problem/minimum_spanning_tree"

#include <cassert>
#include <algorithm>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/spanning_tree/kruskal.cpp"

int main() {
    Scanner in;
    Printer out;

    int n, m;
    in.read(n, m);
    vector<KruskalEdge<ll>> edges;
    edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        int u, v;
        ll w;
        in.read(u, v, w);
        edges.emplace_back(u, v, w, i);
    }
    auto res = kruskal(n, std::move(edges));
    if (!res.exists) return 0;
    out.puts(res.cost);
    for (int i = 0; i < (int)res.edge_id.size(); ++i) {
        if (i) out.print(' ');
        out.print(res.edge_id[i]);
    }
    out.puts();
    return 0;
}
