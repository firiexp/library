#define PROBLEM "https://judge.yosupo.jp/problem/shortest_path"

#include <algorithm>
#include <array>
#include <cassert>
#include <limits>
#include <queue>
#include <tuple>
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
    vector<vector<edge<ll>>> g(n);
    for (int i = 0; i < m; ++i) {
        int a, b, c;
        sc.read(a, b, c);
        g[a].emplace_back(b, c);
    }
    DijkstraResult<ll> result{dijkstra_radix_heap(s, g), vector<int>(n, -1)};
    if (result.dist[t] == INF<ll>) {
        pr.puts(-1);
        return 0;
    }
    vector<int> order{s};
    for (size_t i = 0; i < order.size() && result.parent[t] == -1 && t != s; ++i) {
        int u = order[i];
        for (const auto &e : g[u]) {
            if (e.to == s || result.parent[e.to] != -1) continue;
            if (result.dist[u] + e.cost != result.dist[e.to]) continue;
            result.parent[e.to] = u;
            order.push_back(e.to);
        }
    }
    auto path = result.path_to(t);
    pr.puts(result.dist[t], (int)path.size() - 1);
    for (size_t i = 1; i < path.size(); ++i) pr.puts(path[i - 1], path[i]);
    return 0;
}
