#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_3_B"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../graph/connectivity/lowlink.cpp"

int main() {
    int n, m;
    cin >> n >> m;
    LowLink G(n);
    for (int i = 0; i < m; ++i) {
        int s, t;
        if (scanf("%d %d", &s, &t) != 2) return 1;
        G.add_edge(s, t);
    }
    G.build();
    for (auto &&e : G.bridge) {
        printf("%d %d\n", e.first, e.second);
    }
    return 0;
}
