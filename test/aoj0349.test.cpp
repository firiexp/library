#define PROBLEM "http://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=0349"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../graph/directed/scc.cpp"

int main() {
    static Scanner sc;
    static Printer pr;
    int n;
    sc.read(n);
    SCC g(n, n);
    int answer = 0;
    for (int i = 0; i < n; ++i) {
        int x;
        sc.read(x);
        if (x % n == 0) ++answer;
        else g.add_edge(i, (i + (long long)x) % n);
    }
    g.build(false);
    for (int size : g.sz)
        if (size > 1) answer += size;
    pr.puts(answer);
}
