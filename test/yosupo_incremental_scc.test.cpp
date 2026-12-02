#define PROBLEM "https://judge.yosupo.jp/problem/incremental_scc"

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/unionfind/unionfind.cpp"
#include "../graph/directed/incremental_scc.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    vector<long long> weight(n);
    for (auto &x : weight) in.read(x);
    vector<pair<int, int>> edges(m);
    for (auto &[a, b] : edges) in.read(a, b);
    auto time = incremental_scc(n, edges);
    vector<vector<int>> merges(m + 1);
    for (int i = 0; i < m; ++i) {
        if (time[i] > 0) merges[time[i]].push_back(i);
    }
    const int mod = 998244353;
    UnionFind uf(n);
    long long answer = 0;
    for (int t = 1; t <= m; ++t) {
        for (int i : merges[t]) {
            auto [a, b] = edges[i];
            auto merge = uf.unite(a, b);
            if (!merge) continue;
            auto &x = weight[merge.keep];
            auto y = weight[merge.absorbed];
            answer = (answer + x * y) % mod;
            x = (x + y) % mod;
        }
        out.println(answer);
    }
}
