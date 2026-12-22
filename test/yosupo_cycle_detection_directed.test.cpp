#define PROBLEM "https://judge.yosupo.jp/problem/cycle_detection"

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <utility>
#include <vector>
using namespace std;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/directed/cycle_detection_directed.cpp"

int main() {
    Scanner sc;
    Printer pr;
    int n, m;
    sc.read(n, m);
    vector<pair<int, int>> edges(m);
    for (auto& [u, v] : edges) sc.read(u, v);
    auto cyc = cycle_detection_directed(edges, n);
    if (cyc.empty()) {
        pr.puts(-1);
        return 0;
    }
    pr.puts((int)cyc.size());
    for (int id : cyc) pr.puts(id);
    return 0;
}
