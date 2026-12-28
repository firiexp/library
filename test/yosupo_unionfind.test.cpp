#define PROBLEM "https://judge.yosupo.jp/problem/unionfind"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std;

#include "../datastructure/unionfind/unionfind.cpp"
#include "../util/basic/fastio.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, q;
    in.read(n);
    in.read(q);
    UnionFind uf(n);
    for (int i = 0; i < q; ++i) {
        int t, u, v;
        in.read(t);
        in.read(u);
        in.read(v);
        if(t) out.puts(uf.same(u, v));
        else uf.unite(u, v);
    }
    return 0;
}
