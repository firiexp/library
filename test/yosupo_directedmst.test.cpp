#define PROBLEM "https://judge.yosupo.jp/problem/directedmst"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>
using ll = long long;
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/spanning_tree/chu_liu_edmonds.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m, r;
    in.read(n, m, r);
    ChuLiuEdmonds<ll> dmst(n, r);
    for (int i = 0; i < m; ++i) {
        int a, b;
        ll c;
        in.read(a, b, c);
        dmst.add_edge(a, b, c);
    }
    auto res = dmst.solve();
    if (!res.exists) return 0;
    out.puts(res.cost);
    for (int i = 0; i < n; ++i) {
        if (i) out.print(' ');
        out.print(res.parent[i]);
    }
    out.puts();
    return 0;
}

