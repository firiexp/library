#define PROBLEM "https://judge.yosupo.jp/problem/general_weighted_matching"

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../graph/matching/general_weighted_matching.cpp"

int main() {
    Scanner in;
    Printer out;
    int n, m;
    in.read(n, m);
    vector<tuple<int, int, long long>> edges(m);
    for (auto &[u, v, w] : edges) in.read(u, v, w);
    auto [weight, pairs] = GeneralWeightedMatching<>::solve(n, edges);
    out.println(pairs.size(), weight);
    for (auto [u, v] : pairs) out.println(u, v);
}
