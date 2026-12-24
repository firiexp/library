#define PROBLEM "https://judge.yosupo.jp/problem/unionfind"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <numeric>
#include <vector>
using namespace std;

#include "../datastructure/unionfind/quickfind.cpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;

    int n, q;
    in.read(n, q);
    QuickFind uf(n);
    for (int i = 0; i < q; ++i) {
        int t, u, v;
        in.read(t, u, v);
        if (t) out.puts(uf.same(u, v));
        else uf.unite(u, v);
    }
    return 0;
}
