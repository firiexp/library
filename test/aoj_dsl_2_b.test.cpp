#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_2_B"

#include <cassert>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../datastructure/segmenttree/binaryindexedtree.cpp"

int main() {
    Scanner in;
    Printer out;

    int n, q;
    in.read(n, q);
    BIT<int> s(n);
    for (int i = 0; i < q; ++i) {
        int c, x, y;
        in.read(c, x, y);
        x--;
        if (c == 0) s.add(x, y);
        else out.puts(s.sum(y) - s.sum(x));
    }
    return 0;
}
