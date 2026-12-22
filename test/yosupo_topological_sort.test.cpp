#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/GRL_4_B"

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <numeric>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/directed/topological_sort.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<vector<int>> g(n);
    for (int i = 0; i < m; ++i) {
        int a, b;
        sc.read(a, b);
        g[a].push_back(b);
    }
    auto ord = topological_sort(g);
    for (auto &&x : ord) pr.puts(x);
    return 0;
}
