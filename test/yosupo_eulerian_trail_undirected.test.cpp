#define PROBLEM "https://judge.yosupo.jp/problem/eulerian_trail_undirected"

#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/basic/eulerian_trail.cpp"

int main() {
    Scanner in;
    Printer out;
    int t;
    in.read(t);
    while (t--) {
        int n, m;
        in.read(n, m);
        EulerianTrail<false> g(n);
        for (int i = 0; i < m; ++i) {
            int a, b;
            in.read(a, b);
            g.add_edge(a, b);
        }
        auto res = g.solve();
        if (!res.exists) {
            out.puts("No");
            continue;
        }
        out.puts("Yes");
        for (int i = 0; i < (int)res.vertices.size(); ++i) {
            if (i) out.print(' ');
            out.print(res.vertices[i]);
        }
        out.puts();
        for (int i = 0; i < (int)res.edge_ids.size(); ++i) {
            if (i) out.print(' ');
            out.print(res.edge_ids[i]);
        }
        out.puts();
    }
    return 0;
}
