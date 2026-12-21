#define PROBLEM "https://judge.yosupo.jp/problem/general_matching"

#include <cassert>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/matching/general_matching.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    GeneralMatching gm(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        in.read(u, v);
        gm.add_edge(u, v);
    }
    int ans = gm.max_matching();
    out.puts(ans);
    for (auto&& [u, v] : gm.get_pairs()) {
        out.puts(u, v);
    }
    return 0;
}
