#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/GRL_7_A"

#include <algorithm>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/matching/hopcroft_karp.cpp"

int main() {
    Scanner in;
    Printer out;

    int l, r, m;
    in.read(l, r, m);
    HopcroftKarp bm(l, r);
    for (int i = 0; i < m; ++i) {
        int a, b;
        in.read(a, b);
        bm.add_edge(a, b);
    }

    out.println(bm.max_matching());
    return 0;
}
