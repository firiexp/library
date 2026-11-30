#define PROBLEM "https://judge.yosupo.jp/problem/assignment"

#include <bits/stdc++.h>
using namespace std;
template<class T> constexpr T INF = numeric_limits<T>::max() / 32 * 15 + 208;
#include "../util/basic/fastio.cpp"
#include "../flow/min_cost_flow/primaldual.cpp"

int main() {
    Scanner in;
    Printer out;
    int n;
    in.read(n);
    int s = 2 * n, t = s + 1;
    PrimalDual<int, long long> graph(t + 1);
    vector<vector<int>> ids(n, vector<int>(n));
    for (int i = 0; i < n; ++i) {
        graph.add_edge(s, i, 1, 0);
        graph.add_edge(n + i, t, 1, 0);
        for (int j = 0; j < n; ++j) {
            long long cost;
            in.read(cost);
            ids[i][j] = graph.add_edge(i, n + j, 1, cost);
        }
    }
    auto curve = graph.slope(s, t, n);
    out.println(curve.back().second);
    for (int i = 0; i < n; ++i) {
        if (i) out.print(' ');
        for (int j = 0; j < n; ++j) {
            if (graph.get_edge(ids[i][j]).flow) {
                out.print(j);
                break;
            }
        }
    }
    out.println();
}
