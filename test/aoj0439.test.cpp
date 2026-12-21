#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/0439"

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <utility>
#include <vector>
using namespace std;

template<class T> constexpr T INF = ::numeric_limits<T>::max() / 32 * 15 + 208;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../tree/subtree/auxtree.cpp"

int main() {
    Scanner sc;
    Printer pr;

    int n;
    sc.read(n);
    vector<vector<int>> color(n);
    AuxTree vt(n);
    for (int i = 0; i < n; ++i) {
        int x;
        sc.read(x);
        color[x - 1].emplace_back(i);
    }
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        sc.read(u, v);
        --u;
        --v;
        vt.add_edge(u, v);
    }
    vt.build();

    vector<int> ans(n, INF<int>);
    vector<int> closest(n), dist(n), weight(n);
    for (const auto &vs : color) {
        if (vs.size() < 2) continue;
        auto tree = vt.make(vs);
        for (int v : tree.vertices) dist[v] = n;
        for (int v : vs) {
            closest[v] = v;
            dist[v] = 0;
        }
        auto relax = [&](int u, int v, int w) {
            if (dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                closest[v] = closest[u];
            }
        };
        for (int i = (int)tree.vertices.size() - 1; i > 0; --i) {
            int v = tree.vertices[i], p = tree.parent[i];
            weight[v] = vt.distance(v, p);
            relax(v, p, weight[v]);
        }
        for (int i = 1; i < (int)tree.vertices.size(); ++i) {
            int v = tree.vertices[i], p = tree.parent[i];
            relax(p, v, weight[v]);
            int a = closest[v], b = closest[p];
            if (a == b) continue;
            int d = dist[v] + weight[v] + dist[p];
            ans[a] = min(ans[a], d);
            ans[b] = min(ans[b], d);
        }
    }

    for (auto &&x : ans) pr.puts(x);
    return 0;
}
