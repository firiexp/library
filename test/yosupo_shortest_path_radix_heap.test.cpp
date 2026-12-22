#define PROBLEM "https://judge.yosupo.jp/problem/shortest_path"

#include <algorithm>
#include <array>
#include <cassert>
#include <limits>
#include <utility>
#include <vector>
using namespace std;

using ll = long long;
template<class T> constexpr T INF = ::numeric_limits<T>::max()/32*15+208;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/shortest_path/dijkstra_radix_heap.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n, m, s, t;
    sc.read(n, m, s, t);
    vector<edge<ll>> edges;
    edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        int a, b, c;
        sc.read(a, b, c);
        edges.emplace_back(a, b, c);
    }
    auto result = dijkstra_radix_heap_restore(s, n, edges);
    auto path = result.path_to(t);
    if (path.empty()) {
        pr.puts(-1);
        return 0;
    }
    pr.puts(result.dist[t], (int)path.size() - 1);
    for (size_t i = 1; i < path.size(); ++i) pr.puts(path[i - 1], path[i]);
    return 0;
}
